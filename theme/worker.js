// The compiler prefixes this file with the resource table for this release.
const scope = self.registration.scope;
self.addEventListener("install", (event) =>
  event.waitUntil(self.skipWaiting()),
);
self.addEventListener("activate", (event) =>
  event.waitUntil(self.clients.claim()),
);

async function getPart(part) {
  if (part.gzip && typeof DecompressionStream === "function") {
    try {
      const packed = await fetch(new URL(part.gzip, scope));
      if (packed.ok) {
        const stream = packed.body.pipeThrough(new DecompressionStream("gzip"));
        return new Uint8Array(await new Response(stream).arrayBuffer());
      }
    } catch {
      /* Retry from the uncompressed local copy. */
    }
  }
  const raw = await fetch(new URL(part.raw, scope));
  if (!raw.ok) throw new Error("Game data could not be loaded.");
  return new Uint8Array(await raw.arrayBuffer());
}
async function serve(request) {
  const relative = request.url.slice(scope.length).split("?")[0];
  const resource = assets[relative];
  let response;
  if (resource && request.method === "GET") {
    let index = 0;
    const body = new ReadableStream({
      async pull(controller) {
        if (index === resource.parts.length) return controller.close();
        controller.enqueue(await getPart(resource.parts[index++]));
      },
    });
    response = new Response(body, {
      headers: {
        "Content-Type": resource.type,
        "Content-Length": String(resource.size),
      },
    });
  } else {
    response = await fetch(request);
    if (
      response.type === "opaque" ||
      response.type === "opaqueredirect" ||
      response.status === 0
    )
      return response;
  }
  if (!threadedRoutes.some((route) => relative.startsWith(route)))
    return response;
  const headers = new Headers(response.headers);
  headers.set("Cross-Origin-Opener-Policy", "same-origin");
  headers.set("Cross-Origin-Embedder-Policy", "require-corp");
  return new Response(response.body, {
    status: response.status,
    statusText: response.statusText,
    headers,
  });
}
self.addEventListener("fetch", (event) => {
  if (event.request.url.startsWith(scope))
    event.respondWith(serve(event.request));
});
