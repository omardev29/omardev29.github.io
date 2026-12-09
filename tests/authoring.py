"""Integration tests for the installed CLI, using disposable authoring libraries."""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

REPO = Path(__file__).resolve().parents[1]
WEB = REPO / "web"


def run(root, *args, status=0):
    proc = subprocess.run([WEB, *args], cwd=root, text=True, capture_output=True)
    assert proc.returncode == status, (args, proc.stdout, proc.stderr)
    return proc.stdout + proc.stderr


def read_json(path):
    return json.loads(path.read_text())


with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    shutil.copy(REPO / "web.site", root)
    shutil.copytree(REPO / "theme", root / "theme")
    run(root, "new", "game", "work/demo")
    source = root / "work/demo"
    manifest = source / "WEBBUILD"
    run(root, "new", "app", "work/demo", status=3)
    targets = [
        f"{system}-{arch}{suffix}"
        for system, suffix in (("linux", "-glibc"), ("linux", "-musl"), ("freebsd", ""),
                               ("openbsd", ""), ("netbsd", ""))
        for arch in ("x64", "arm64", "armv7", "riscv64")
    ] + ["windows-x64", "windows-arm64", "android-arm64", "android-universal", "ios-arm64",
         "macos-universal", "universal", "linux-riscv64-musl-drm"]
    (source / "my build.bin").write_bytes(b"sample")
    text = 'title {A <Demo>}\ntype = "game"\nBODY {A game.}\nbinaries {\n'
    text += "".join(f'  {target} = "my build.bin"\n' for target in targets) + "}\n"
    manifest.write_text(text)
    run(source, "check")
    assert "Add my build.bin" in run(source, "make", "--dry-run")
    assert not (root / "content").exists()
    run(source, "make")
    permanent = root / "content/projects/demo"
    published = (permanent / "publication.json").read_bytes()
    run(source, "make", status=3)
    run(root, "verify")
    page = (root / "dist/projects/demo/index.html").read_text()
    assert "A &lt;Demo&gt;" in page and "RISC-V 64" in page and hashlib.sha256(b"sample").hexdigest() in page
    assert "demo" in (root / "dist/projects/games/index.html").read_text()
    assert "demo" not in (root / "dist/projects/apps/index.html").read_text()
    manifest.write_text('title {Edited}\ntype = "game"\nbody {Updated.}\n')
    assert "Remove my build.bin" in run(source, "make", "--update", "--dry-run")
    run(source, "make", "--update")
    assert (permanent / "publication.json").read_bytes() == published
    assert not (permanent / "my build.bin").exists()
    manifest.write_text(text.replace('  windows-x64', '  invalid-one').replace('  ios-arm64','  invalid-two'))
    diagnostics = run(source, "make", "--update", status=2)
    assert "invalid-one" in diagnostics and "invalid-two" in diagnostics
    assert (permanent / "publication.json").read_bytes() == published
    for name in ("first-post", "second-post"):
        run(root, "new", "blog", f"work/{name}")
        run(root, "make", f"work/{name}")
    run(root, "new", "app", "work/small-tool")
    run(root, "make", "work/small-tool")
    assert "More games" not in (root / "dist/projects/small-tool/index.html").read_text()
    article = (root / "dist/text/first-post/index.html").read_text()
    assert "second-post" in article and "<script" not in article and "<link" not in article
    original_date = (root / "content/blog/first-post/publication.json").read_bytes()
    run(root, "edit", "blog", "first-post", "work/revision")
    run(root, "edit", "blog", "first-post", "work/revision", status=3)
    run(root, "edit", "blog", "missing", "work/unused", status=3)
    revision = root / "work/revision/BLOGBUILD"
    revision.write_text(revision.read_text().replace("Untitled", "Renamed article"))
    run(root, "make", "work/revision", "--update")
    assert (root / "content/blog/first-post/publication.json").read_bytes() == original_date
    for route in ["blog", "blog/first-post", "text", "text/first-post"]:
        assert "Renamed article" in (root / "dist" / route / "index.html").read_text()

    run(root, "new", "game", "work/hosted")
    remote = root / "work/hosted/WEBBUILD"
    ref = "release:example/arcade@v1.2/"
    hosted = ('title {Hosted}\ntype = game\nbody {Public release build.}\n'
              'releasehost = "https://games.example.org"\nthreads = false\nbinaries {\n'
              f'  windows-x64 = "{ref}game.zip"\n  emscripten = "{ref}index.html"\n}}\n')
    remote.write_text(hosted)
    run(root, "make", "work/hosted", "--dry-run")
    run(root, "make", "work/hosted")
    detail = (root / "dist/projects/hosted/index.html").read_text()
    assert "https://github.com/example/arcade/releases/download/v1.2/game.zip" in detail
    assert 'data-entry="https://games.example.org/example/arcade/v1.2/index.html"' in detail
    assert not (root / "dist/projects/hosted/runtime").exists()
    assert not (root / "dist/projects/hosted/downloads").exists()
    for invalid in [hosted.replace("threads = false", "threads = maybe"),
                    hosted.replace("@v1.2/", "@/"), hosted.replace("index.html", "export.zip"),
                    hosted.replace("https://games.example.org", "http://games.example.org")]:
        remote.write_text(invalid)
        run(root, "check", "work/hosted", status=2)
    inventory = read_json(root / "dist/release.json")
    shutil.rmtree(root / "work")
    run(root, "build")
    assert read_json(root / "dist/release.json") == inventory
    run(root, "release")
    assert read_json(root / "release.json") == inventory
    (root / "dist/index.html").write_text("corrupt")
    run(root, "verify", status=4)
    # Simulate termination between the source and output renames.
    tx = root / ".web/transaction"
    tx.mkdir()
    permanent.rename(tx / "old-source")
    permanent.mkdir()
    (permanent / "WEBBUILD").write_text("interrupted")
    (tx / "journal.json").write_text(json.dumps([
        {"live":"content/projects/demo","fresh":"source","old":"old-source","existed":True},
        {"live":"dist","fresh":"output","old":"old-output","existed":True},
    ]))
    run(root, "build")
    assert (permanent / "publication.json").read_bytes() == published
    run(root, "verify")
print("Authoring, architecture targets, updates, recovery and release checks passed.")
