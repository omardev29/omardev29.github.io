(() => {
  const themes = ["web1", "neo", "cyber", "material"];
  const entryThemes = ["web1", "cyber"];
  let choice = "random";
  let entryTheme;
  try {
    const saved = localStorage.getItem("arcade-style");
    if (themes.includes(saved) || saved === "rotate") choice = saved;
  } catch {}
  try {
    entryTheme = sessionStorage.getItem("arcade-entry-theme");
  } catch {}

  function apply(value, advance) {
    let current = value;
    if (value === "random") {
      if (!entryThemes.includes(entryTheme)) {
        entryTheme = entryThemes[Math.floor(Math.random() * entryThemes.length)];
        try {
          sessionStorage.setItem("arcade-entry-theme", entryTheme);
        } catch {}
      }
      current = entryTheme;
    }
    if (value === "rotate") {
      let index = 0;
      try {
        index = Number(sessionStorage.getItem("arcade-index")) || 0;
        if (advance) index = (index + 1) % themes.length;
        sessionStorage.setItem("arcade-index", String(index));
      } catch {}
      current = themes[index] || themes[0];
    }
    document.documentElement.dataset.theme = current;
  }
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
          if (choice === "random") localStorage.removeItem("arcade-style");
          else localStorage.setItem("arcade-style", choice);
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
