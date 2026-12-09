#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <vector>
#include <json.hpp>
#include <picosha2.h>
#include <zlib.h>
namespace fs = std::filesystem;
using std::string;
using std::vector;
using json = nlohmann::json;
using path = fs::path;
using Mapping = std::map<string, string>;
struct Failure : std::runtime_error {
  int code;
  Failure(string message, int status = 2)
      : std::runtime_error(message), code(status) {}
};
string read(const path &p) {
  std::ifstream in(p, std::ios::binary);
  if (!in)
    throw Failure("Cannot read " + p.string(), 4);
  return {std::istreambuf_iterator<char>(in), {}};
}
void write(const path &p, const string &data) {
  fs::create_directories(p.parent_path());
  std::ofstream out(p, std::ios::binary);
  out.write(data.data(), data.size());
  out.close();
  if (!out)
    throw Failure("Cannot write " + p.string(), 4);
}
string trim(string s) {
  auto start = s.find_first_not_of(" \t\r\n");
  return start == string::npos
             ? ""
             : s.substr(start, s.find_last_not_of(" \t\r\n") - start + 1);
}
string lower(string s) {
  for (char &c : s)
    if (c >= 'A' && c <= 'Z')
      c += 32;
  return s;
}
string esc(const string &s) {
  string out;
  for (char c : s)
    switch (c) {
    case '&':
      out += "&amp;";
      break;
    case '<':
      out += "&lt;";
      break;
    case '>':
      out += "&gt;";
      break;
    case '"':
      out += "&quot;";
      break;
    default:
      out += c;
    }
  return out;
}
string urlpath(const string &s) {
  string result;
  for (unsigned char c : s) {
    if (std::isalnum(c) || string("-._~/").find(c) != string::npos)
      result += c;
    else {
      const char *hex = "0123456789ABCDEF";
      result += '%';
      result += hex[c >> 4];
      result += hex[c & 15];
    }
  }
  return result;
}
bool inside(const path &p, const path &base) {
  auto rel =
      fs::weakly_canonical(p).lexically_relative(fs::weakly_canonical(base));
  return !rel.empty() && *rel.begin() != "..";
}
string utc() {
  auto t = std::time(nullptr);
  char buf[32];
  std::strftime(buf, sizeof(buf), "%FT%TZ", std::gmtime(&t));
  return buf;
}
string sha(const path &p) {
  std::ifstream file(p, std::ios::binary);
  picosha2::hash256_one_by_one h;
  std::array<char, 65536> buf;
  while (file) {
    file.read(buf.data(), buf.size());
    h.process(buf.begin(), buf.begin() + file.gcount());
  }
  if (!file.eof())
    throw Failure("Cannot hash " + p.string(), 4);
  h.finish();
  return picosha2::get_hash_hex_string(h);
}
string scalar(string s) {
  s = trim(s);
  if (s.starts_with('"'))
    return json::parse(s).get<string>();
  if (s.empty() || s.find_first_of(" \t\"") != string::npos)
    throw Failure("Quote values containing spaces.");
  return s;
}
struct Record {
  path dir;
  bool blog = false;
  Mapping fields, binaries;
  vector<std::pair<string, string>> images;
  string id, date;
  json stats = json::object();
  string get(const string &key) const {
    auto it = fields.find(key);
    return it == fields.end() ? "" : it->second;
  }
  string group() const { return blog ? "blog" : "projects"; }
  string route() const { return group() + "/" + id + "/"; }
};
bool target(const string &s) {
  static const std::regex valid(
      "emscripten|universal|linux-(x64|arm64|armv7|riscv64|x86)-(glibc|musl)(-("
      "drm|wayland|x11))?|(freebsd|netbsd|openbsd)-(x64|arm64|armv7|riscv64|"
      "x86)|windows-(x86|x64|arm64|universal)|macos-(x64|arm64|universal)|"
      "android-(x64|x86|arm64|armv7|riscv64|universal)|ios-(arm64|universal)");
  return std::regex_match(s, valid);
}
// A release reference identifies a public GitHub release asset without fetching
// it at build time.
struct ReleaseAsset {
  string repository, tag, file;
  string download() const {
    return "https://github.com/" + repository + "/releases/download/" + tag +
           "/" + file;
  }
};
std::optional<ReleaseAsset> release_asset(const string &value) {
  if (!value.starts_with("release:"))
    return {};
  static const std::regex syntax(
      R"(^release:([a-zA-Z0-9_-]+/[a-zA-Z0-9_-][a-zA-Z0-9._-]*)@([a-zA-Z0-9_-][a-zA-Z0-9._-]*)/([a-zA-Z0-9_-][a-zA-Z0-9._-]*)$)");
  std::smatch m;
  if (!std::regex_match(value, m, syntax))
    throw Failure("Expected release:OWNER/REPOSITORY@TAG/ASSET.");
  return ReleaseAsset{m[1], m[2], m[3]};
}
void regular(const path &dir, const string &name) {
  path p = name;
  if (p == "WEBBUILD" || p == "BLOGBUILD" || p == "publication.json" ||
      p == "stats.json")
    throw Failure("Reserved resource name: " + name);
  if (p.empty() || p.is_absolute() || !inside(dir / p, dir) ||
      !fs::is_regular_file(dir / p))
    throw Failure("Missing or invalid local file: " + name);
  for (const auto &part : p)
    if (part == ".." || part == ".")
      throw Failure("Use a normalized local path: " + name);
}
Record parse(path dir) {
  Record r;
  r.dir = dir;
  r.blog = fs::exists(dir / "BLOGBUILD");
  if (r.blog == fs::exists(dir / "WEBBUILD"))
    throw Failure("Expected exactly one WEBBUILD or BLOGBUILD in " +
                  dir.string());
  path file = dir / (r.blog ? "BLOGBUILD" : "WEBBUILD");
  string data = read(file);
  if (data.starts_with("\xEF\xBB\xBF"))
    data.erase(0, 3);
  (void)json(data).dump(); // Validate UTF-8 before interpreting any fields.
  std::istringstream input(data);
  string line, block;
  int n = 0, opening = 0;
  std::set<string> seen, mapkeys;
  vector<string> diagnostics;
  static const std::regex field(R"(^([A-Za-z]+)\s*(=|\{)(.*)$)");
  static const std::regex pair(
      R"re(^("(?:\\.|[^"\\])*"|[a-z0-9-]+)\s*=\s*(.+)$)re");
  try {
    while (std::getline(input, line)) {
      ++n;
      try {
        if (line.ends_with('\r'))
          line.pop_back();
        string t = trim(line);
        std::smatch m;
        if (!block.empty()) {
          if (t == "}") {
            block.clear();
            continue;
          }
          if (block == "binaries" || block == "images") {
            if (t.empty())
              continue;
            if (!std::regex_match(t, m, pair))
              throw Failure("Expected a key = value pair.");
            auto key = scalar(m[1]), value = scalar(m[2]);
            if (!mapkeys.insert(key).second)
              throw Failure("Duplicate key: " + key);
            if (block == "binaries") {
              if (!target(key))
                throw Failure("Unknown binary target: " + key);
              if (!release_asset(value))
                regular(dir, value);
              r.binaries[key] = value;
            } else {
              regular(dir, key);
              if (value.empty())
                throw Failure("Missing image description.");
              r.images.emplace_back(key, value);
            }
          } else {
            if (line.starts_with("\\}"))
              line.erase(0, 1);
            r.fields[block] += line + "\n";
          }
          continue;
        }
        if (t.empty())
          continue;
        if (!std::regex_match(t, m, field))
          throw Failure("Expected a field.");
        string key = lower(m[1]), op = m[2], rest = trim(m[3]);
        if (!seen.insert(key).second)
          throw Failure("Duplicate field: " + key);
        bool literal = key == "body" || key == "footer" || key == "title";
        bool map = !r.blog && (key == "images" || key == "binaries");
        bool simple = key == "tags" || key == "id" ||
                      (!r.blog && (key == "type" || key == "repo" ||
                                   key == "cover" || key == "compression" ||
                                   key == "threads" || key == "releasehost"));
        if (op == "=" && simple) {
          r.fields[key] = scalar(rest);
          if (key == "cover")
            regular(dir, r.fields[key]);
        } else if (op == "{" && (literal || map)) {
          if (rest.empty()) {
            block = key;
            opening = n;
            mapkeys.clear();
          } else if (literal && rest.ends_with('}'))
            r.fields[key] = trim(rest.substr(0, rest.size() - 1));
          else
            throw Failure("Malformed block.");
        } else
          throw Failure("Invalid field or syntax: " + key);
      } catch (const std::exception &e) {
        diagnostics.push_back(file.string() + ":" + std::to_string(n) + ": " +
                              e.what());
      }
    }
    if (!diagnostics.empty()) {
      string errors;
      for (auto &message : diagnostics)
        errors += message + "\n";
      throw Failure(trim(errors));
    }
    if (!block.empty()) {
      n = opening;
      throw Failure("Unclosed " + block + " block.");
    }
    for (auto &[key, value] : r.fields)
      value = trim(value);
    if (r.get("title").empty() || r.get("title").contains('\n') ||
        r.get("body").empty())
      throw Failure("A one-line title and body are required.");
    if (!r.blog && r.get("type") != "game" && r.get("type") != "app")
      throw Failure("Expected type game or app.");
    r.id = r.get("id").empty() ? dir.filename().string() : r.get("id");
    if (!std::regex_match(r.id, std::regex("[a-z0-9]+(-[a-z0-9]+)*")) ||
        (!r.blog && (r.id == "games" || r.id == "apps")))
      throw Failure("Invalid or reserved ID: " + r.id);
    if (seen.contains("compression") && r.get("compression") != "auto" &&
        r.get("compression") != "off")
      throw Failure("Expected compression auto or off.");
    if (seen.contains("threads") &&
        (r.get("threads") != "true" && r.get("threads") != "false"))
      throw Failure("threads must be true or false.");
    if (seen.contains("threads") && !r.binaries.contains("emscripten"))
      throw Failure("threads requires a web export.");
    if (seen.contains("releasehost") &&
        !std::regex_match(
            r.get("releasehost"),
            std::regex(R"(^https://[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)+$)")))
      throw Failure(
          "releasehost must be an HTTPS origin without a trailing slash.");
    if (r.binaries.contains("emscripten") &&
        release_asset(r.binaries.at("emscripten"))) {
      if (r.get("releasehost").empty() ||
          !r.binaries.at("emscripten").ends_with(".html"))
        throw Failure("A web release requires an HTML asset and releasehost.");
    } else if (r.binaries.contains("emscripten")) {
      path entry = r.binaries.at("emscripten");
      if (entry.extension() != ".html" || entry.parent_path().empty())
        throw Failure("Place the web export in a dedicated subdirectory.");
      for (auto &e :
           fs::recursive_directory_iterator(dir / entry.parent_path()))
        if (e.is_symlink() || (!e.is_directory() && !e.is_regular_file()))
          throw Failure("Unsupported export resource: " + e.path().string());
    }
    if (seen.contains("repo") &&
        !std::regex_match(
            r.get("repo"),
            std::regex("https://(github.com|gitlab.com|codeberg.org)/"
                       "[A-Za-z0-9_.-]+(/[A-Za-z0-9_.-]+)+")))
      throw Failure("Expected a GitHub, GitLab or Codeberg project URL.");
  } catch (const std::exception &e) {
    if (!diagnostics.empty())
      throw Failure(e.what());
    throw Failure(file.string() + ":" + std::to_string(n) + ": " + e.what());
  }
  return r;
}
