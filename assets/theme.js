(() => {
  const themes = ["web1", "neo", "cyber", "material"];
  let choice = document.documentElement.dataset.theme;
  function apply(value, advance) {
    let current = value;
    try {
      if (value === "rotate") {
        let index = Number(sessionStorage.getItem("arcade-index") || 0);
        if (advance) index = (index + 1) % themes.length;
        sessionStorage.setItem("arcade-index", String(index));
        current = themes[index];
      }
    } catch {
      current = themes[0];
    }
    document.documentElement.dataset.theme = themes.includes(current)
      ? current
      : themes[0];
  }
  try {
    choice = localStorage.getItem("arcade-style") || choice;
  } catch {}
  apply(
    choice,
    performance.getEntriesByType("navigation")[0]?.type === "navigate",
  );
  document.addEventListener("DOMContentLoaded", () => {
    const select = document.querySelector("#style");
    if (select) {
      select.value = choice;
      select.addEventListener("change", () => {
        choice = select.value;
        try {
          localStorage.setItem("arcade-style", choice);
        } catch {}
        apply(choice, true);
      });
    }
    const host = document.querySelector("[data-player]");
    if (host && new URLSearchParams(location.search).has("play")) {
      host.dataset.runtime = host.dataset.entry;
      const status = document.createElement("p");
      status.textContent = "Loading game…";
      host.replaceChildren(status);
      const script = document.createElement("script");
      script.src = new URL(
        "assets/player.js",
        new URL(host.dataset.worker, location.href),
      );
      document.body.append(script);
      host.scrollIntoView({ block: "center" });
    }
    document.addEventListener("pointerdown", (event) => {
      const btn = event.target.closest(".button");
      if (
        !btn ||
        document.documentElement.dataset.theme !== "material" ||
        matchMedia("(prefers-reduced-motion: reduce)").matches
      )
        return;
      const wave = document.createElement("i");
      wave.className = "ripple";
      const rect = btn.getBoundingClientRect();
      wave.style.left = event.clientX - rect.left + "px";
      wave.style.top = event.clientY - rect.top + "px";
      btn.append(wave);
      wave.addEventListener("animationend", () => wave.remove(), {
        once: true,
      });
    });
  });
})();
