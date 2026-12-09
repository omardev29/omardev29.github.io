# Omar's Arcade

An independent, ad-free games and apps archive with a development blog. The site, authoring templates, CLI commands, help, diagnostics and published content are in **English**. Keep authored text in English when importing it. Web 1.0, Neobrutalism, Cyberpunk and Material 3 share the same content. With JavaScript enabled, each new tab session starts with an equal chance of Web 1.0 or Cyberpunk. It keeps that style through navigation and reloads. Pick a specific style to remember it across visits, or choose **Random on entry** to restore the default. **Alternate** cycles through all four styles as you navigate. The plain HTML edition of the blog is at `/text/`.

## Build and publish

On Linux or another POSIX development host, use Make, a C compiler and a C++23 compiler. The frontend has no package installation step. Compression, hashing and JSON support are vendored. Only the optional repository statistics command needs curl and a network connection.

```sh
make -j
./web build
./web verify
./web release
```

Serve `dist/` locally with any static HTTP server. The game launcher needs HTTPS or localhost. `web release` copies the verified publishing snapshot into the root because this repository uses GitHub Pages from `main /`. Review and commit source and snapshot together. Pushing to main publishes GitHub Pages. In Cloudflare Pages, connect this repository, select main, set the build command to `make -j2 && ./web build && ./web verify` and the output directory to `dist`. Alternatively upload that same directory to a configured Pages project with Wrangler. The Cloudflare artifact includes its HTTP header configuration.

## Add content

```sh
./web new game work/my-game
# Edit work/my-game/WEBBUILD and put the exported files beside it.
./web check work/my-game
./web make work/my-game --dry-run
./web make work/my-game
./web verify
./web release
```

Run `web make` inside the working folder if the executable is on your PATH. Import consumes only declared resources and the dedicated web export directory. The permanent source goes into `content/projects/<id>/` or `content/blog/<id>/`. Existing IDs require `--update`. Dates are set once and preserved during rebuilds. `web new app` and `web new blog` provide the other templates. Refresh optional code-host metrics with `web stats refresh [ID]`, then rebuild.

```text
title {My Game}
type = "game"
body {A short description in English.}
binaries {
  linux-x64-glibc = "files/game.tar.gz"
  linux-arm64-musl = "files/game-arm.tar.gz"
  linux-riscv64-musl = "files/game-riscv.tar.gz"
  emscripten = "browser/index.html"
}
```

All binary fields are optional. The three primary CPU families are x64, ARM and RISC-V 64. Use `arm64` or `armv7` for the ARM ABI and `riscv64` for 64-bit RISC-V. Linux accepts glibc or musl and optional drm, wayland or x11. FreeBSD, NetBSD and OpenBSD take an architecture. Windows and macOS have their own supported targets, as do Android and iOS. Use `universal` for a platform-independent distribution.

## Release recovery

Rebuild from the desired commit in a separate checkout, verify its checksums and redeploy its static artifact. For branch-based Pages, publish an explicitly reviewed restoration commit. Original authoring files and publication dates live in Git. K Dash's PCK and WebAssembly module are the uploaded binaries. Its launch wrapper enables isolation and initializes English for first-time players while preserving existing saves.

[CLI and manifest reference](docs/cli.md) · [Optional binary targets](docs/binary-targets.md) · [Visual themes](docs/themes.md)

The automated mirror accepts the repository variable `CLOUDFLARE_PROJECT_NAME` and secrets `CLOUDFLARE_ACCOUNT_ID` and `CLOUDFLARE_API_TOKEN`. Use a Cloudflare Pages project that accepts Direct Upload for that mode. To deploy manually to such a project, build and verify locally and run `npx wrangler pages deploy dist --project-name YOUR_PROJECT --branch main`.

Run the CLI integration suite with `python3 tests/authoring.py` after compiling. It uses a temporary site and exercises imports, updates, optional binary targets, classic blog pages, recovery from an interrupted transaction and release checksums.

## Regression tests

Pushes to main and pull requests run the CLI, browser and release-host suites. To reproduce them locally:

```sh
make -j && ./web build
python3 tests/authoring.py
node --test tests/releases.test.mjs
python3 -m pip install playwright==1.62.0
python3 -m playwright install chromium
python3 tests/browser.py
```

Set `CHROMIUM` to use an existing Chromium executable. Browser tests launch temporary local sites and check the actual project and blog pages, theme persistence, fallback and detected download order, and embedded and standalone players. The release-host tests use fixture assets and require no GitHub credentials.
