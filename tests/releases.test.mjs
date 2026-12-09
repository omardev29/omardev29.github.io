import test from "node:test";
import assert from "node:assert/strict";
import worker from "../hosting/releases/worker.mjs";

test("release origin streams the selected GitHub asset with playable headers", async (t) => {
  const calls = [];
  t.mock.method(globalThis, "fetch", async (url, options) => {
    calls.push({ url, options });
    return new Response("asset", {
      headers: { "Content-Disposition": "attachment" },
    });
  });
  const env = { REPOSITORIES: "team/game" };
  const request = (name) =>
    new Request("https://play.example/team/game/v2/" + name);
  for (const [file, type] of [
    ["index.html", "text/html"],
    ["game.wasm", "application/wasm"],
    ["scripts/game.js", "application/javascript"],
  ]) {
    const reply = await worker.fetch(request(file), env);
    assert.ok(reply.headers.get("Content-Type").startsWith(type));
    assert.equal(reply.headers.get("Content-Disposition"), null);
    assert.equal(
      reply.headers.get("Cross-Origin-Embedder-Policy"),
      "require-corp",
    );
    assert.equal(await reply.text(), "asset");
    assert.equal(
      calls.at(-1).url,
      "https://github.com/team/game/releases/download/v2/" +
        file.replaceAll("/", "__"),
    );
  }
  assert.equal(
    (await worker.fetch(request("game.wasm.br"), env)).headers.get(
      "Content-Encoding",
    ),
    "br",
  );
  assert.equal(
    (await worker.fetch(request("game.wasm"), { REPOSITORIES: "other/repo" }))
      .status,
    404,
  );
  assert.equal(
    (
      await worker.fetch(
        new Request(request("index.html"), { method: "POST" }),
        env,
      )
    ).status,
    405,
  );
  assert.equal(calls.length, 4);
});
