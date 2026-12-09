(async () => {
  const list = document.querySelector("[data-downloads]");
  if (!list) return;
  const hints = navigator.userAgentData;
  let info = {};
  try {
    info =
      (await hints?.getHighEntropyValues([
        "architecture",
        "bitness",
        "wow64",
      ])) || {};
  } catch {
    /* The browser may withhold architecture information. */
  }
  const ua = navigator.userAgent;
  const platform = hints?.platform || ua;
  const systems = [
    ["android", /android/i],
    ["ios", /iphone|ipad|ipod|^ios$/i],
    ["windows", /windows/i],
    ["macos", /mac/i],
    ["freebsd", /freebsd/i],
    ["openbsd", /openbsd/i],
    ["netbsd", /netbsd/i],
    ["linux", /linux/i],
  ];
  const desktopModeIPad = /mac/i.test(platform) && navigator.maxTouchPoints > 1;
  const os = desktopModeIPad
    ? "ios"
    : systems.find(([, pattern]) => pattern.test(platform))?.[0];
  if (!os) return;
  let cpu = "";
  if (info.architecture === "x86" && info.bitness)
    cpu = info.bitness === "64" || info.wow64 ? "x64" : "x86";
  else if (info.architecture === "arm" && info.bitness)
    cpu = info.bitness === "64" ? "arm64" : "armv7";
  else if (
    /riscv64/i.test(ua) ||
    (info.architecture === "riscv" && info.bitness === "64")
  )
    cpu = "riscv64";
  else if (/aarch64|arm64/i.test(ua)) cpu = "arm64";
  else if (/armv7/i.test(ua)) cpu = "armv7";
  else if (/x86_64|amd64|win64|wow64/i.test(ua)) cpu = "x64";

  // Preserve the compiler's fallback order within each group. Browsers do not
  // report libc or the active Linux display backend reliably.
  function score(row) {
    const [system, arch] = row.dataset.target.split("-");
    if (system !== os) return 0;
    if (cpu && arch === cpu) return 3;
    if (arch === "universal") return 2;
    return cpu ? 0 : 1;
  }
  const rows = [...list.children];
  rows.sort((a, b) => score(b) - score(a));
  list.append(...rows);
})();
