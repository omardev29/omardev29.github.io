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
