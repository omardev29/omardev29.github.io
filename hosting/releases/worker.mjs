// Run this worker on a game-specific origin. Only repositories listed by the
// operator can supply executable content on that origin.
const types = {
  html: "text/html; charset=utf-8",
  js: "application/javascript",
  mjs: "application/javascript",
  wasm: "application/wasm",
  css: "text/css",
  json: "application/json",
  png: "image/png",
  svg: "image/svg+xml",
  jpg: "image/jpeg",
  webp: "image/webp",
  ogg: "audio/ogg",
  wav: "audio/wav",
  mp3: "audio/mpeg",
  ico: "image/x-icon",
};

export default {
  async fetch(request, env) {
    if (!["GET", "HEAD"].includes(request.method)) {
      return new Response("Method not allowed", {
        status: 405,
        headers: { Allow: "GET, HEAD" },
      });
    }
    const [owner, repo, tag, ...files] = new URL(request.url).pathname
      .slice(1)
      .split("/");
    const allowed = (env.REPOSITORIES || "")
      .toLowerCase()
      .split(",")
      .map((value) => value.trim());
    if (
      !files.length ||
      ![owner, repo, tag, ...files].every((s) =>
        /^[a-z0-9_-][a-z0-9._-]*$/i.test(s),
      ) ||
      !allowed.includes((owner + "/" + repo).toLowerCase())
    )
      return new Response("Unknown asset", { status: 404 });
    // GitHub assets have flat names. An export's media/icon.png is uploaded
    // as media__icon.png; the browser can still request its original path.
    const asset = files.join("__");
    const headers = { "Accept-Encoding": "identity" };
    if (request.headers.has("Range"))
      headers.Range = request.headers.get("Range");
    const response = await fetch(
      "https://github.com/" +
        owner +
        "/" +
        repo +
        "/releases/download/" +
        tag +
        "/" +
        asset,
      { method: request.method, headers, redirect: "follow" },
    );
    if (!response.ok)
      return new Response("Release asset unavailable", {
        status: response.status,
      });
    const result = new Headers();
    for (const key of [
      "Content-Length",
      "Content-Range",
      "Accept-Ranges",
      "ETag",
      "Last-Modified",
    ]) {
      if (response.headers.has(key)) result.set(key, response.headers.get(key));
    }
    const parts = asset.toLowerCase().split(".");
    let extension = parts.pop();
    if (extension === "gz" || extension === "br") {
      result.set("Content-Encoding", extension === "gz" ? "gzip" : "br");
      extension = parts.pop();
    }
    result.set("Content-Type", types[extension] || "application/octet-stream");
    result.set("X-Content-Type-Options", "nosniff");
    result.set("Cross-Origin-Opener-Policy", "same-origin");
    result.set("Cross-Origin-Embedder-Policy", "require-corp");
    result.set("Cross-Origin-Resource-Policy", "cross-origin");
    return new Response(response.body, {
      status: response.status,
      headers: result,
    });
  },
};
