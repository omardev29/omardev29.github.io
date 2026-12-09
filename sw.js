const assets = {"projects/k-dash/runtime/index.js":{"parts":[{"gzip":"projects/k-dash/runtime/web-parts/558d30cf9a4f8f082450d0f5-0.gzbin","raw":"projects/k-dash/runtime/web-parts/558d30cf9a4f8f082450d0f5-0.bin"}],"size":358563,"type":"text/javascript"},"projects/k-dash/runtime/index.pck":{"parts":[{"gzip":"projects/k-dash/runtime/web-parts/cda0b57e309eac1254893ed6-0.gzbin","raw":"projects/k-dash/runtime/web-parts/cda0b57e309eac1254893ed6-0.bin"},{"gzip":"projects/k-dash/runtime/web-parts/a9e50f7e081f4ad36104f358-1.gzbin","raw":"projects/k-dash/runtime/web-parts/a9e50f7e081f4ad36104f358-1.bin"}],"size":10474144,"type":"application/octet-stream"},"projects/k-dash/runtime/index.wasm":{"parts":[{"gzip":"projects/k-dash/runtime/web-parts/fde390133f4193af71fb455c-0.gzbin","raw":"projects/k-dash/runtime/web-parts/fde390133f4193af71fb455c-0.bin"},{"gzip":"projects/k-dash/runtime/web-parts/fe1238a87b03abce2335cdce-1.gzbin","raw":"projects/k-dash/runtime/web-parts/fe1238a87b03abce2335cdce-1.bin"},{"gzip":"projects/k-dash/runtime/web-parts/7a598dcaeb5adc6088a056c5-2.gzbin","raw":"projects/k-dash/runtime/web-parts/7a598dcaeb5adc6088a056c5-2.bin"},{"gzip":"projects/k-dash/runtime/web-parts/507ef40949c30ce82415578f-3.gzbin","raw":"projects/k-dash/runtime/web-parts/507ef40949c30ce82415578f-3.bin"},{"gzip":"projects/k-dash/runtime/web-parts/c0903bf9cce56c73c648e9a4-4.gzbin","raw":"projects/k-dash/runtime/web-parts/c0903bf9cce56c73c648e9a4-4.bin"}],"size":36179702,"type":"application/wasm"}};
const threadedRoutes = ["projects/k-dash/"];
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
