(async () => {
  const host = document.querySelector("[data-runtime]");
  if (!host) return;
  const message = host.querySelector("p");
  try {
    if (!("serviceWorker" in navigator))
      throw new Error(
        "This game needs a secure connection and service workers.",
      );
    await navigator.serviceWorker.register(host.dataset.worker);
    await navigator.serviceWorker.ready;
    if (!navigator.serviceWorker.controller || !crossOriginIsolated) {
      if (sessionStorage.getItem("game-reload") === location.href)
        throw new Error(
          "Game isolation is unavailable. Try opening the player in a new tab.",
        );
      sessionStorage.setItem("game-reload", location.href);
      location.reload();
      return;
    }
    sessionStorage.removeItem("game-reload");
    const frame = document.createElement("iframe");
    frame.title = host.dataset.title;
    frame.allow = "autoplay; fullscreen; gamepad; cross-origin-isolated";
    frame.allowFullscreen = true;
    frame.src = host.dataset.runtime;
    host.replaceChildren(frame);
    frame.addEventListener("load", () => frame.focus());
  } catch (error) {
    message.textContent = error.message;
  }
})();
