# CLI and manifest reference

Build the C++23 tool with `make`. Run it from anywhere inside the site containing `web.site`. Commands below assume the executable is on PATH. From the repository root, use `./web`.

| Command | Result |
| --- | --- |
| `web new game DIR`, `web new app DIR`, `web new blog DIR` | Create a template in a new work directory. |
| `web check [DIR]` | Validate the manifest and its local resources. Defaults to the current directory. |
| `web make [DIR] --dry-run` | Preview the import and asset sizes. Add `--update` when previewing a replacement. |
| `web make [DIR]` | Import one manifest into the permanent library and regenerate the site. |
| `web make [DIR] --update` | Replace an existing entry with the same ID. Omitted downloads are removed. The original publication date is retained. |
| `web build` | Rebuild dist/ offline from the permanent content library and theme sources. |
| `web verify` | Check the generated snapshot, internal links, resource sizes and inventory checksums. |
| `web release` | Copy the verified snapshot to the repository root for branch-based GitHub Pages. Review and commit the source and snapshot together. |
| `web stats refresh [ID]` | Refresh optional repository statistics. Rebuild to show new values. |
| `web help COMMAND`, `web --version` | Show command help or the tool version. |

## Write a project

Use exactly one WEBBUILD per project folder. Use UTF-8. Field names are case-insensitive. Text blocks accept a single line or multiple lines separated into paragraphs by blank lines. On a line of its own, a closing brace ends a block. Start the line with a backslash to include a literal closing brace. Text is escaped for HTML.

```text
id = "orbit"
type = "game"
title {Orbit}
body {
Fly through the debris field and return to the station.

Use the arrow keys to steer.
}
tags = "arcade, space"
cover = "media/cover.webp"
images {
  "media/station.webp" = "The ship approaching the station."
}
binaries {
  linux-riscv64-musl = "downloads/orbit.tar.gz"
  emscripten = "browser/index.html"
}
compression = "auto"
footer {Made during the winter jam.}
```

Title, body and type are required. Type is either game or app. An omitted ID defaults to the directory name. Use lowercase letters, digits and hyphens for IDs. The optional repo field accepts an HTTPS project URL on GitHub, GitLab or Codeberg. Compression accepts auto or off. Native downloads and web exports are independent. [Binary targets](binary-targets.md)

## Publish or edit a post

A BLOGBUILD needs only a title and body. It also accepts id, tags and footer. The first import records the publication time in UTC. The graphical blog and its plain HTML edition are generated from the same source.

```text
title {How the archive handles game downloads}
body {
Each native download carries a SHA-256 checksum so a reader can verify the file.
}
```

After a successful import, the source lives under content/blog/ or content/projects/. To revise it, copy that entry into a work directory, edit its manifest or assets and use `web make DIR --update`. Run `web verify` and `web release` before committing. A build uses the permanent library even after the temporary directory has been deleted.

## Revise or rename a blog post by ID

Find **Post ID** beside the publication date and reading time on the post, including in the plain HTML edition. It is also the last component of its public URL. For example, “Keeping K Dash playable” at `/blog/archive-notes/` has the ID `archive-notes`. Use that ID even when two posts have the same title. From the repository root:

```sh
./web edit blog archive-notes work/revise-notes
# Edit title and body in work/revise-notes/BLOGBUILD. Keep the existing id.
./web make work/revise-notes --update --dry-run
./web make work/revise-notes --update
./web verify
./web release
```

The edit command writes a working copy in a new directory. Updating regenerates both blog editions, their indexes and related entries. The original URL and publication date stay the same when the title changes.
