"""Browser regression suite. Build web and dist/ before running this file."""
from contextlib import contextmanager
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
from threading import Thread

from playwright.sync_api import expect, sync_playwright

ROOT = Path(__file__).resolve().parents[1]
TARGETS = ["netbsd-x64", "linux-riscv64-musl", "macos-universal", "linux-x64-glibc",
           "windows-x64", "linux-arm64-musl", "android-arm64", "ios-arm64"]


class SilentHandler(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass


@contextmanager
def serve(directory):
    with ThreadingHTTPServer(("127.0.0.1", 0), partial(SilentHandler, directory=directory)) as server:
        thread = Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            yield f"http://127.0.0.1:{server.server_port}"
        finally:
            server.shutdown()
            thread.join()


def fixture(root):
    shutil.copy(ROOT / "web.site", root)
    shutil.copytree(ROOT / "theme", root / "theme")
    for mode in ["single", "threaded", "packed", "hosted", "hosted-threaded"]:
        folder = root / "work" / mode
        folder.mkdir(parents=True)
        web = "release:fixtures/arcade@v2/index.html" if mode.startswith("hosted") else "web/index.html"
        lines = ["title {Fixture}", "body {Fixture runtime.}", "type = game",
                 "threads = " + str(mode.endswith("threaded")).lower(),
                 'releasehost = "https://play.example.org"', "binaries {",
                 f'emscripten = "{web}"']
        lines.extend(f'{target} = "release:fixtures/arcade@v2/{target}.zip"' for target in TARGETS)
        (folder / "WEBBUILD").write_text("\n".join(lines + ["}"]))
        if not mode.startswith("hosted"):
            (folder / "web").mkdir()
            (folder / "web/index.html").write_text("<html lang=en><p>Runtime ready</p></html>")
            if mode == "packed":
                (folder / "web/payload.data").write_bytes(b"abc"*30000)
        subprocess.run([ROOT / "web", "make"], cwd=folder, check=True, stdout=subprocess.DEVNULL)


def check_site(browser, base):
    context = browser.new_context(viewport={"width":360,"height":800}, reduced_motion="reduce")
    page = context.new_page()
    page.goto(base)
    assert page.locator("html").get_attribute("data-theme") in ("web1","cyber")
    for width in [360, 1440]:
        page.set_viewport_size({"width":width,"height":800})
        for theme in ["web1","neo","cyber","material"]:
            page.locator("#style").select_option(theme)
            expect(page.locator("html")).to_have_attribute("data-theme",theme)
            assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    page.get_by_role("navigation",name="Main menu").get_by_text("Games",exact=True).click()
    expect(page.locator("html")).to_have_attribute("data-theme","material")
    game = page.locator("main .row").first
    if game.count():
        title = game.locator("strong").inner_text()
        game.click()
        expect(page.locator("h1")).to_have_text(title)
        check_reading_styles(page)
    page.goto(base+"/blog/")
    post = page.locator("main .row").first
    if post.count():
        post.click()
        expect(page.locator("article time")).to_be_visible()
        expect(page.locator("article p").filter(has_text="Post ID").locator("code")).to_have_text(page.url.rstrip("/").split("/")[-1])
        check_reading_styles(page)
    context.close()
    with browser.new_context(java_script_enabled=False) as plain:
        p = plain.new_page()
        p.goto(base+"/text/")
        article = p.locator("li a").first
        if article.count():
            article.click()
        expect(p.locator("script,link[rel=stylesheet]")).to_have_count(0)


def check_reading_styles(page):
    prose = page.locator("article .prose").first
    original = prose.inner_text()
    page.emulate_media(reduced_motion="no-preference")
    for theme in ["neo", "material", "cyber", "web1"]:
        page.locator("#style").select_option(theme)
        assert prose.inner_text() == original
        if theme == "cyber":
            expect(prose).to_have_css("font-family", '"Barlow Semi Condensed", sans-serif')
            assert page.evaluate("document.fonts.ready.then(() => document.fonts.check('500 24px \"Barlow Semi Condensed\"'))")
            word = prose.locator("p:first-child .signal-word").first
            if word.count():
                expect(word).to_have_css("animation-name", "signal-split")
            second = prose.locator("p:nth-child(2)")
            if second.count():
                expect(second).to_have_css("animation-name", "signal-slip")
            page.emulate_media(reduced_motion="reduce")
            assert prose.evaluate("el => el.getAnimations({subtree:true}).length === 0")
            page.emulate_media(reduced_motion="no-preference")
        else:
            assert prose.evaluate("el => el.getAnimations({subtree:true}).length === 0")
    page.emulate_media(reduced_motion="reduce")


def check_mobile_layout(browser, base):
    with browser.new_context(is_mobile=True, has_touch=True) as context:
        page = context.new_page()
        for width, height in [(320, 568), (390, 844), (740, 360)]:
            page.set_viewport_size({"width":width, "height":height})
            for route in ["/", "/projects/games/", "/projects/single/", "/projects/single/play/"]:
                page.goto(base + route)
                for theme in ["neo", "cyber", "material"]:
                    page.locator("#style").select_option(theme)
                    page.evaluate("window.scrollTo(0, document.documentElement.scrollHeight)")
                    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth"), (theme, route, width)
                    footer = page.locator("footer").bounding_box()
                    assert footer["y"] + footer["height"] <= height + 1, (theme, route, height)
                    if route.endswith("/play/"):
                        page.evaluate("window.scrollTo(0, 0)")
                        player = page.locator(".standalone").bounding_box()
                        assert player["height"] >= 128
                        assert player["y"] + player["height"] + footer["height"] <= height + 1, (theme, width, height)


def check_downloads(browser, base):
    scenarios = [("Windows","x86","64","windows-x64"),("macOS","","","macos-universal"),
                 ("Linux","arm","64","linux-arm64-musl"),("Linux","x86","64","linux-x64-glibc"),
                 ("NetBSD","x86","64","netbsd-x64"),("Linux","riscv","64","linux-riscv64-musl"),
                 ("Android","arm","64","android-arm64"),("iOS","arm","64","ios-arm64"),
                 ("Plan9","","","windows-x64"),("Windows","arm","64","windows-x64")]
    for platform,cpu,bits,first in scenarios:
        page = browser.new_page()
        data = json.dumps({"platform":platform,"architecture":cpu,"bitness":bits})
        page.add_init_script(f"""const info={data};Object.defineProperty(navigator,'userAgentData',
          {{value:{{platform:info.platform,getHighEntropyValues:async()=>info}}}});""")
        page.goto(base+"/projects/single/")
        rows = page.locator("[data-target]")
        expect(rows.first).to_have_attribute("data-target",first)
        expect(rows).to_have_count(len(TARGETS))
        page.close()
    with browser.new_context(java_script_enabled=False) as plain:
        p = plain.new_page()
        p.goto(base+"/projects/single/")
        keys = p.locator("[data-target]").evaluate_all("(els)=>els.map(e=>e.dataset.target)")
        assert keys[:2] == ["windows-x64","macos-universal"] and keys[-1] == "linux-riscv64-musl"


def check_players(browser, base):
    for mode in ["single","threaded","packed","hosted","hosted-threaded"]:
        with browser.new_context() as context:
            page = context.new_page()
            if mode.startswith("hosted"):
                page.route("https://play.example.org/**",lambda r:r.fulfill(content_type="text/html",headers={"Cross-Origin-Embedder-Policy":"require-corp","Cross-Origin-Resource-Policy":"cross-origin"},body="<p>Runtime ready</p>"))
            for entry in ["?play=1","play/"]:
                page.goto(f"{base}/projects/{mode}/{entry}")
                expect(page.frame_locator("iframe").get_by_text("Runtime ready")).to_be_visible(timeout=25000)
                assert page.evaluate("crossOriginIsolated") == mode.endswith("threaded")
                child = page.locator("iframe").element_handle().content_frame()
                assert child.evaluate("crossOriginIsolated") == mode.endswith("threaded")
                if mode == "packed":
                    assert child.evaluate("async()=> (await (await fetch('payload.data')).text()).length") == 90000
                if mode in ["single","hosted"]:
                    assert not page.evaluate("!!navigator.serviceWorker.controller")


with tempfile.TemporaryDirectory() as temp, sync_playwright() as pw:
    root = Path(temp)
    fixture(root)
    browser = pw.chromium.launch(executable_path=os.environ.get("CHROMIUM"),args=["--no-sandbox"])
    with serve(ROOT/"dist") as base:
        check_site(browser,base)
    with serve(root/"dist") as base:
        check_mobile_layout(browser,base)
        check_downloads(browser,base)
        check_players(browser,base)
    browser.close()
print("Browser checks passed for navigation, themes, downloads and player modes.")
