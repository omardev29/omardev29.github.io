#pragma once
constexpr size_t part_size = 8 * 1024 * 1024;
string sha_name(const string &s) {
  return picosha2::hash256_hex_string(s).substr(0, 24);
}
void copy_file_to(path source, path dest) {
  fs::create_directories(dest.parent_path());
  fs::copy_file(source, dest, fs::copy_options::overwrite_existing);
}
string gzip_bytes(const string &raw) {
  z_stream z{};
  z.zalloc = [](void *, unsigned a, unsigned b) -> void * {
    return std::calloc(a, b);
  };
  z.zfree = [](void *, void *p) { std::free(p); };
  if (deflateInit2(&z, 6, Z_DEFLATED, 31, 8, Z_DEFAULT_STRATEGY) != Z_OK)
    throw Failure("Cannot initialize gzip.", 4);
  string result(deflateBound(&z, raw.size()), '\0');
  z.next_in = (Bytef *)raw.data();
  z.avail_in = raw.size();
  z.next_out = (Bytef *)result.data();
  z.avail_out = result.size();
  int status = deflate(&z, Z_FINISH);
  result.resize(z.total_out);
  deflateEnd(&z);
  if (status != Z_STREAM_END)
    throw Failure("Compression failed.", 4);
  return result;
}
// The worker reconstructs oversized resources at their original URL. The export
// can use fetch, streaming WASM compilation, or XMLHttpRequest without patches.
void export_tree(const Record &r, const path &out, json &routes) {
  path entry = r.binaries.at("emscripten"),
       source = r.dir / entry.parent_path();
  path prefix = path(r.route()) / "runtime";
  for (auto &e : fs::recursive_directory_iterator(source)) {
    if (!e.is_regular_file())
      continue;
    path rel = prefix / e.path().lexically_relative(source);
    auto size = e.file_size();
    auto ext = e.path().extension();
    bool compress =
        r.get("compression") != "off" &&
        (ext == ".wasm" || ext == ".pck" || ext == ".data" || ext == ".js") &&
        size > 65536;
    if (!compress && size <= part_size) {
      copy_file_to(e.path(), out / rel);
      continue;
    }
    json resource = {{"parts", json::array()},
                     {"size", size},
                     {"type", ext == ".wasm" ? "application/wasm"
                              : ext == ".js" ? "text/javascript"
                                             : "application/octet-stream"}};
    std::ifstream input(e.path(), std::ios::binary);
    int i = 0;
    while (input.peek() != EOF) {
      string bytes(part_size, '\0');
      input.read(bytes.data(), bytes.size());
      bytes.resize(input.gcount());
      if (input.bad())
        throw Failure("Cannot read export.", 4);
      string base =
          (prefix / "web-parts" / (sha_name(bytes) + "-" + std::to_string(i++)))
              .generic_string();
      write(out / (base + ".bin"), bytes);
      json part = {{"raw", base + ".bin"}};
      if (compress) {
        string gz = gzip_bytes(bytes);
        if (gz.size() < bytes.size()) {
          write(out / (base + ".gzbin"), gz);
          part["gzip"] = base + ".gzbin";
        }
      }
      resource["parts"].push_back(part);
    }
    routes[urlpath(rel.generic_string())] = resource;
  }
}
