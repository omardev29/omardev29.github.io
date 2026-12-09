#pragma once
string paragraphs(string s, bool themed = false) {
  std::istringstream lines(s);
  string out, line, paragraph;
  auto flush = [&] {
    if (!paragraph.empty()) {
      static const std::regex accent(R"(\S{5,})");
      std::smatch word;
      if (themed && std::regex_search(paragraph, word, accent)) {
        out += "<p>" + esc(word.prefix()) + "<span class=\"signal-word\">" +
               esc(word.str()) + "</span>" + esc(word.suffix()) + "</p>";
      } else {
        out += "<p>" + esc(paragraph) + "</p>";
      }
      paragraph.clear();
    }
  };
  while (std::getline(lines, line)) {
    if (trim(line).empty())
      flush();
    else
      paragraph += (paragraph.empty() ? "" : " ") + line;
  }
  flush();
  return themed && !out.empty() ? "<div class=\"prose\">" + out + "</div>" : out;
}
string anchor(string href, string label, string cls = "") {
  return "<a class=\"" + cls + "\" href=\"" + esc(href) + "\">" + esc(label) +
         "</a>";
}
string navigation(const string &up, const string &destination,
                  const string &title, const string &current) {
  return "<a href=\"" + up + destination + "\"" +
         (destination == current ? " aria-current=\"page\"" : "") + ">" +
         esc(title) + "</a>";
}
string prefix(string route) {
  string up;
  for (char c : route)
    if (c == '/')
      up += "../";
  return up.empty() ? "./" : up;
}
string site_title = "Omar’s Arcade", featured = "k-dash",
       initial_theme = "web1";
string shell(string route, string title, string body, bool classic = false) {
  string up = prefix(route);
  string head =
      "<!doctype html><html lang=\"en\" data-theme=\"" + esc(initial_theme) +
      "\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" "
      "content=\"width=device-width, initial-scale=1\"><title>" +
      esc(title) + (title == site_title ? "" : " | " + esc(site_title)) +
      "</title>";
  if (classic)
    return head + "<meta name=\"robots\" content=\"noindex\"></head><body>" +
           body + "</body></html>\n";
  return head + "<script src=\"" + up +
         "assets/theme.js\"></script><link rel=\"stylesheet\" href=\"" + up +
         "assets/site.css\"></head><body><a class=\"skip\" href=\"#main\">Skip "
         "to content</a><div class=\"site\"><header><a class=\"brand\" "
         "href=\"" +
         up +
         "\">OMAR<span> / </span>ARCADE</a><nav aria-label=\"Main menu\">" +
         navigation(up, "projects/", "Projects", route) +
         navigation(up, "projects/games/", "Games", route) +
         navigation(up, "projects/apps/", "Apps", route) +
         navigation(up, "blog/", "Blog", route) +
         "</nav><label class=\"styles\">Style <select id=\"style\"><option "
         "value=\"random\">Random on entry</option><option "
         "value=\"web1\">Web 1.0</option><option "
         "value=\"neo\">Neobrutalism</option><option "
         "value=\"cyber\">Cyberpunk</option><option "
         "value=\"material\">Material 3</option><option "
         "value=\"rotate\">Alternate</option></select></label></header><main "
         "id=\"main\">" +
         body + "</main><footer>" + esc(site_title) +
         " <span>Independent games &amp; development "
         "notes</span></footer></div></body></html>\n";
}
string asset(const string &name) { return "media/" + urlpath(name); }
string cards(const vector<Record> &items, string up, bool blogs = false,
             string type = "") {
  string s;
  for (const auto &r : items) {
    if (r.blog != blogs || (!type.empty() && r.get("type") != type))
      continue;
    string meta = r.blog                    ? r.date.substr(0, 10)
                  : r.get("type") == "game" ? "Game"
                                            : "App";
    s += "<a class=\"row\" href=\"" + up + r.route() +
         "\"><span class=\"row-icon\" aria-hidden=\"true\">" +
         (r.blog ? "&#9998;" : "&#9656;") + "</span><span><small>" + meta +
         "</small><strong>" + esc(r.get("title")) +
         "</strong></span><b aria-hidden=\"true\">↗</b></a>";
  }
  return s.empty() ? "<p>No entries yet.</p>"
                   : "<div class=\"rows\">" + s + "</div>";
}
std::set<string> tags(const Record &r) {
  std::istringstream in(r.get("tags"));
  string tag;
  std::set<string> result;
  while (std::getline(in, tag, ','))
    if (!trim(tag).empty())
      result.insert(lower(trim(tag)));
  return result;
}
vector<Record> related(const Record &r, const vector<Record> &items) {
  auto own = tags(r);
  vector<std::pair<int, Record>> ranked;
  for (auto &other : items) {
    if (other.blog != r.blog || other.id == r.id ||
        (!r.blog && other.get("type") != "game"))
      continue;
    int n = 0;
    for (auto &t : tags(other))
      n += own.contains(t);
    ranked.emplace_back(n, other);
  }
  std::stable_sort(ranked.begin(), ranked.end(),
                   [](auto &a, auto &b) { return a.first > b.first; });
  vector<Record> result;
  for (auto &[score, entry] : ranked) {
    result.push_back(entry);
    if (result.size() == 3)
      break;
  }
  return result;
}
string blogmeta(const Record &r) {
  std::istringstream words(r.get("body"));
  string word;
  int count = 0;
  while (words >> word)
    ++count;
  return "<time datetime=\"" + esc(r.date) + "\">" + esc(r.date.substr(0, 10)) +
         "</time> · " + std::to_string(std::max(1, (count + 199) / 200)) +
         " min read";
}
string poster(const Record &r, string up) {
  string img = r.get("cover");
  if (img.empty())
    return "<div class=\"poster fallback\"><strong>" + esc(r.get("title")) +
           "</strong></div>";
  return "<img class=\"poster\" width=\"960\" height=\"540\" src=\"" + up +
         r.route() + asset(img) + "\" alt=\"" + esc(r.get("title")) +
         " cover\">";
}
string binary_label(const string &key) {
  static const Mapping labels = {{"linux", "Linux"},
                                 {"windows", "Windows"},
                                 {"macos", "macOS"},
                                 {"freebsd", "FreeBSD"},
                                 {"openbsd", "OpenBSD"},
                                 {"netbsd", "NetBSD"},
                                 {"ios", "iOS"},
                                 {"android", "Android"},
                                 {"riscv64", "RISC-V 64"},
                                 {"x64", "x86-64"},
                                 {"x86", "x86"},
                                 {"arm64", "ARM64"},
                                 {"armv7", "ARMv7"},
                                 {"drm", "DRM/KMS"},
                                 {"wayland", "Wayland"},
                                 {"x11", "X11"},
                                 {"universal", "Universal"}};
  std::istringstream input(key);
  string part, label;
  int count = 0;
  while (std::getline(input, part, '-')) {
    label += (count++ ? " · " : "") +
             (labels.contains(part) ? labels.at(part) : part);
  }
  if (key.starts_with("linux-") && count == 3)
    label += " · Multi-environment";
  return label;
}
// This order is also the complete no-JavaScript download experience.
auto download_priority(const string &key) {
  static const vector<string> systems = {"windows", "macos",   "linux",
                                         "freebsd", "openbsd", "netbsd",
                                         "android", "ios",     "universal"};
  static const vector<string> cpus = {"x64",   "universal", "arm64",
                                      "armv7", "x86",       "riscv64"};
  std::istringstream input(key);
  string os, cpu, libc;
  std::getline(input, os, '-');
  std::getline(input, cpu, '-');
  std::getline(input, libc, '-');
  return std::tuple(cpu == "riscv64",
                    std::find(systems.begin(), systems.end(), os) -
                        systems.begin(),
                    std::find(cpus.begin(), cpus.end(), cpu) - cpus.begin(),
                    !input.eof(), key);
}
void render(const path &root, const path &out, vector<Record> items) {
  fs::create_directories(out / "assets");
  for (auto name : {"theme.js", "player.js", "downloads.js", "site.css"})
    copy_file_to(root / "theme" / name, out / "assets" / name);
  for (const auto& font : fs::directory_iterator(root/"theme/fonts"))
    copy_file_to(font.path(),out/"assets/fonts"/font.path().filename());
  std::sort(items.begin(), items.end(), [](const auto &a, const auto &b) {
    return a.date != b.date ? a.date > b.date : a.id < b.id;
  });
  auto page = [&](string route, string title, string body,
                  bool classic = false) {
    write(out / route / "index.html", shell(route, title, body, classic));
  };
  auto hero = std::find_if(items.begin(), items.end(),
                           [](auto &r) { return !r.blog && r.id == featured; });
  if (hero == items.end())
    hero = std::find_if(items.begin(), items.end(),
                        [](auto &r) { return !r.blog; });
  string directory = "<aside class=\"directory\"><div "
                     "class=\"wordmark\">Omar’s<br><i>Arcade</i></div><p>A "
                     "personal collection of games, software and notes from "
                     "development.</p><h2>Directory</h2>" +
                     anchor("projects/", "All projects") +
                     anchor("projects/games/", "Games") +
                     anchor("projects/apps/", "Apps") +
                     anchor("blog/", "Development blog") + "</aside>";
  if (hero != items.end() && hero->binaries.contains("emscripten")) {
    const auto position = directory.find("<p>");
    directory.insert(position,
                     "<a class=\"dial\" href=\"" + hero->route() +
                         "?play=1\"><span aria-hidden=\"true\">▶</span>Play " +
                         esc(hero->get("title")) + "</a>");
  }
  string feature;
  if (hero != items.end()) {
    string action =
        hero->binaries.contains("emscripten")
            ? (hero->get("type") == "game" ? "Play now" : "Launch app")
            : "View project";
    feature =
        "<section class=\"feature\"><h1>Featured project</h1><a class=\"art\" "
        "href=\"" +
        hero->route() + "\">" + poster(*hero, "") +
        "</a><div class=\"feature-line\"><h2>" + esc(hero->get("title")) +
        "</h2>" +
        anchor(hero->route() +
                   (hero->binaries.contains("emscripten") ? "?play=1" : ""),
               action, "button") +
        "</div></section>";
  }
  page("", site_title,
       "<div class=\"home\">" + directory + "<div class=\"broadcast\">" +
           feature + "<h2>Project archive</h2>" + cards(items, "") +
           "<h2>Latest writing</h2>" + cards(items, "", true) + "</div></div>");
  for (string type : {"", "game", "app"}) {
    string route = "projects/" + (type.empty() ? string() : type + "s/");
    string up = prefix(route);
    string title = type.empty()    ? "All projects"
                   : type == "app" ? "Apps"
                                   : "Games";
    page(route, title,
         "<section class=\"content\"><h1>" + title +
             "</h1><nav class=\"filters\">" +
             navigation(up, "projects/", "All projects", route) +
             navigation(up, "projects/games/", "Games", route) +
             navigation(up, "projects/apps/", "Apps", route) + "</nav>" +
             cards(items, up, false, type) + "</section>");
  }
  page("blog/", "Development blog",
       "<section class=\"content\"><h1>Development blog</h1>" +
           cards(items, "../", true) + "</section>");
  string textindex = "<h1>Development blog</h1><ul>";
  json routes = json::object();
  json threaded = json::array();
  string headers;
  for (auto &r : items) {
    string route = r.route(), up = prefix(route), title = r.get("title");
    const string body = r.get("body"), footer = r.get("footer");
    auto recs = related(r, items);
    string detail =
        "<article class=\"content\">" +
        anchor(up + r.group() + "/", r.blog ? "← Blog" : "← Projects") +
        "<h1>" + esc(title) + "</h1>";
    if (r.blog) {
      string metadata = "<p>" + blogmeta(r) + " · Post ID <code>" + esc(r.id) + "</code></p>";
      detail += metadata + paragraphs(body, true) + paragraphs(footer, true);
      string links;
      for (auto &next : recs)
        links +=
            "<li>" + anchor("../" + next.id + "/", next.get("title")) + "</li>";
      page("text/" + r.id + "/", title,
           anchor("../", "Blog index") + "<h1>" + esc(title) + "</h1>" +
               metadata + paragraphs(body) + paragraphs(footer) +
               (links.empty() ? ""
                              : "<h2>More reading</h2><ul>" + links + "</ul>"),
           true);
      textindex +=
          "<li>" + anchor(r.id + "/", title) + " · " + blogmeta(r) + "</li>";
    } else {
      for (auto &[name, alt] : r.images)
        copy_file_to(r.dir / name, out / route / "media" / name);
      if (!r.get("cover").empty())
        copy_file_to(r.dir / r.get("cover"),
                     out / route / "media" / r.get("cover"));
      if (r.binaries.contains("emscripten")) {
        auto remote = release_asset(r.binaries.at("emscripten"));
        size_t before = routes.size();
        if (!remote)
          export_tree(r, out, routes);
        bool threads = r.get("threads") == "true";
        if (threads) {
          threaded.push_back(route);
          headers += "/" + route +
                     "*\n  Cross-Origin-Opener-Policy: same-origin\n  "
                     "Cross-Origin-Embedder-Policy: require-corp\n";
        }
        string flags = " data-threads=\"" + string(threads ? "true" : "false") +
                       "\" data-parts=\"" +
                       (routes.size() > before ? "true" : "false") + "\"";

        string runtime =
            "runtime/" +
            urlpath(path(r.binaries.at("emscripten")).filename().string());
        if (remote)
          runtime = r.get("releasehost") + "/" + remote->repository + "/" +
                    remote->tag + "/" + remote->file;
        string action = r.get("type") == "game" ? "Play game" : "Launch app";
        detail += "<div class=\"player\" data-player" + flags +
                  " data-entry=\"" + runtime + "\" data-title=\"" + esc(title) +
                  "\" data-worker=\"" + up + "sw.js\">" + poster(r, up) +
                  "<a class=\"button launch\" href=\"?play=1\">" + action +
                  "</a></div>" + anchor("play/", "Open standalone player");
        string standalone =
            "<div class=\"standalone\" " + flags + " data-runtime=\"" +
            (remote ? runtime : "../" + runtime) + "\" data-worker=\"" + up +
            "../sw.js\" data-title=\"" + esc(title) + "\"><p>Loading " +
            esc(title) + "…</p></div><script src=\"" + up +
            "../assets/player.js\"></script>";
        page(route + "play/", title, standalone);
      } else if (!r.get("cover").empty())
        detail += poster(r, up);
      detail += paragraphs(body, true);
      for (auto &[name, alt] : r.images)
        detail += "<figure><img loading=\"lazy\" src=\"" + asset(name) +
                  "\" alt=\"" + esc(alt) + "\"><figcaption>" + esc(alt) +
                  "</figcaption></figure>";
      string downloads;
      vector<string> keys;
      for (const auto &[key, name] : r.binaries)
        if (key != "emscripten")
          keys.push_back(key);
      std::sort(keys.begin(), keys.end(), [](const auto &a, const auto &b) {
        return download_priority(a) < download_priority(b);
      });
      for (const auto &key : keys) {
        const auto &name = r.binaries.at(key);
        auto remote = release_asset(name);
        string filename =
            remote ? remote->file : path(name).filename().string();
        string url, metadata;
        if (remote) {
          url = remote->download();
          metadata = " · GitHub Release " + esc(remote->tag);
        } else {
          path dest = path(route) / "downloads" / key / filename;
          copy_file_to(r.dir / name, out / dest);
          url = up + urlpath(dest.generic_string());
          metadata = " (" + std::to_string(fs::file_size(out / dest)) +
                     " bytes)<details><summary>SHA-256</summary><code>" +
                     sha(out / dest) + "</code></details>";
        }
        downloads += "<li data-target=\"" + key + "\">" +
                     anchor(url, binary_label(key) + " · " + filename) +
                     metadata + "</li>";
      }
      if (!downloads.empty())
        detail += "<h2>Downloads</h2><ul data-downloads>" + downloads +
                  "</ul><script defer src=\"" + up +
                  "assets/downloads.js\"></script>";
      if (!r.get("repo").empty()) {
        detail += "<p>" + anchor(r.get("repo"), "Source repository") + "</p>";
        for (auto &[key, value] : r.stats.items())
          detail += "<p>" + esc(key) + ": " +
                    esc(value.at("value").get<string>()) + " · checked " +
                    esc(value.at("checked").get<string>()) + "</p>";
      }
      detail += paragraphs(footer, true);
    }
    if (!recs.empty() && (r.blog || r.get("type") == "game"))
      detail += "<h2>" + string(r.blog ? "More reading" : "More games") +
                "</h2>" + cards(recs, up, r.blog);
    page(route, title, detail + "</article>");
  }
  page("text/", "Blog index", textindex + "</ul>", true);
  write(out / "sw.js", "const assets = " + routes.dump() +
                           ";\nconst threadedRoutes = " + threaded.dump() +
                           ";\n" + read(root / "theme/worker.js"));
  write(out / "_headers", headers + "/sw.js\n  Cache-Control: no-cache\n");
  write(out / ".nojekyll", "");
}
