# Optional binary targets

A project can declare any subset of these keys inside `binaries {}`, including none. Each key points to one local file relative to WEBBUILD. Quote paths containing spaces. The three primary CPU families are x64, ARM and 64-bit RISC-V.

| Platform | Key pattern | Accepted values |
| --- | --- | --- |
| Linux | `linux-CPU-LIBC` or `linux-CPU-LIBC-DISPLAY` | CPU is x64, arm64, armv7, riscv64 or x86. LIBC is glibc or musl. DISPLAY is drm, wayland or x11. Omit DISPLAY for a multi-environment build. |
| FreeBSD, OpenBSD, NetBSD | `freebsd-CPU`, `openbsd-CPU`, `netbsd-CPU` | x64, arm64, armv7, riscv64 or x86 |
| Windows | `windows-CPU` | x64, arm64, x86 or universal |
| macOS | `macos-CPU` | x64, arm64 or universal |
| Android | `android-CPU` | arm64, armv7, riscv64, x64, x86 or universal |
| iOS | `ios-CPU` | arm64 or universal |
| Portable package | `universal` | Describe the required runtime in the project body. |
| Web export | `emscripten` | HTML entry point inside a dedicated directory. The importer copies its full tree. |

For example, `linux-riscv64-musl-drm` labels a 64-bit RISC-V build using musl and DRM/KMS. The same project can independently offer `netbsd-arm64` and `windows-x64`. Each native download includes its filename, size and SHA-256 digest.

## Download order

The HTML lists Windows x64 first, followed by other Windows builds, macOS, Linux, the BSDs, mobile and portable packages. RISC-V builds appear last in that default order. On a browser that reports a platform, matching downloads move to the top. An exact CPU match takes precedence over a platform-wide universal build. When only the OS is available, a platform-wide universal build takes priority. An unsupported CPU with no compatible universal build keeps the original ordering. The page keeps every download visible. Linux libc and display protocol remain author-supplied labels.

## Use GitHub Releases

A binary value can be a local path or a reference in the form `release:OWNER/REPOSITORY@TAG/ASSET`. Use a **public** release, an explicit tag and the exact uploaded filename. Use letters, digits, periods, underscores and hyphens in tag and asset names. The build remains offline. A successful build validates the reference syntax; the selected release and filenames must exist when the visitor opens them.

```text
releasehost = "https://arcade-release-games.YOUR-SUBDOMAIN.workers.dev"
threads = false
binaries {
  windows-x64 = "release:example/orbit@v1.4/orbit-win64.zip"
  linux-riscv64-musl = "dist/orbit-linux-riscv64.tar.gz"
  emscripten = "release:example/orbit@v1.4/index.html"
}
```

Native assets link directly to GitHub and need no release host. A remote Emscripten build uses a dedicated HTTPS game origin because GitHub serves release assets as attachments. Only references are stored in the site. Existing local exports and downloads continue to work.

### Configure the web release host once

1. Edit `REPOSITORIES` in `hosting/releases/wrangler.toml` to list the trusted repositories allowed to run code on this game origin, separated by commas.
2. With a Cloudflare Workers account configured in Wrangler, run `npx wrangler deploy --config hosting/releases/wrangler.toml`. Use the resulting HTTPS origin as `releasehost`, without a trailing slash. This Worker is separate from the optional Pages mirror.
3. Upload the exported HTML and its companion files to **the same tagged release**. For raylib, these commonly include JS, WASM and an optional data pack. Godot can also need a PCK, icons and audio worklets. Upload the individual files. For a nested file such as `audio/theme.ogg`, upload it under the flat asset name `audio__theme.ogg`. Avoid filename collisions with this mapping. Keep relative paths in the export and use the root HTML asset as the entry point.
4. Open the project in a browser and check its standalone player. Use a new release tag when publishing an updated export so all of its resources refer to the same version.

The Worker streams files from GitHub with browser-appropriate MIME types and isolation headers. The hosting provider's transfer and request limits apply. The site author chooses whether to keep an independent copy by using a local binary path instead.

### Choose the threading mode

Set `threads = true` for a raylib/Emscripten export built with pthreads or a Godot export built with thread support. The project and standalone player establish cross-origin isolation before launching the iframe. K Dash explicitly uses this mode. Set `threads = false` (the default) for single-threaded exports. Web Audio and AudioWorklets alone do not require the threaded setting. This flag controls the player environment; compile the game itself in the corresponding mode. A single-threaded local export with compressed or split resources still uses a service worker to deliver those resources.

At build time, the C++ renderer reads the threads field and emits a data-threads attribute for both player entry points. For a threaded project it also adds the project route to the service worker and writes COOP (same-origin) and COEP (require-corp) rules to the Cloudflare Pages headers file. On GitHub Pages the service worker adds those headers to the route's responses. If the opening document still lacks isolation, player.js requests one reload and checks again. It delegates the cross-origin-isolated permission to the game iframe. Under HTTPS or localhost this environment lets a pthread-enabled Emscripten runtime use SharedArrayBuffer for shared WebAssembly memory and Web Workers for the threads themselves.
