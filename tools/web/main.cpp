#include "content.hpp"
#include "assets.hpp"
#include "render.hpp"
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>

struct Lock {
  int fd;
  explicit Lock(const path &root) {
    fs::create_directories(root / ".web");
    fd = open((root / ".web/lock").c_str(), O_CREAT | O_RDWR, 0600);
    if (fd < 0)
      throw Failure("Cannot open site lock.", 4);
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
      close(fd);
      throw Failure("Another build is running.", 3);
    }
  }
  ~Lock() { close(fd); }
};
vector<Record> library(const path &root) {
  vector<Record> items;
  for (string group : {"projects", "blog"}) {
    path base = root / "content" / group;
    if (!fs::exists(base))
      continue;
    for (auto &d : fs::directory_iterator(base)) {
      if (!d.is_directory())
        continue;
      auto r = parse(d.path());
      if (r.group() != group || r.id != d.path().filename())
        throw Failure("Content identity mismatch: " + d.path().string());
      r.date = json::parse(read(d.path() / "publication.json")).at("published");
      if (fs::exists(d.path() / "stats.json"))
        r.stats = json::parse(read(d.path() / "stats.json"));
      items.push_back(r);
    }
  }
  return items;
}
void verify(const path &out, bool inventory = true) {
  if (!fs::is_regular_file(out / "index.html"))
    throw Failure("Build the site first.", 4);
  static const std::regex attr(R"re( (?:href|src)="([^"]+)")re");
  static const std::regex css_resource(
      R"re(url\(\s*["']?([^)"' ]+)["']?\s*\))re");
  uintmax_t total = 0;
  json hashes = json::object();
  for (auto &e : fs::recursive_directory_iterator(out)) {
    if (!e.is_regular_file() || e.path() == out / "release.json")
      continue;
    auto rel = e.path().lexically_relative(out);
    if (e.file_size() > 25 * 1024 * 1024)
      throw Failure("Cloudflare Pages file limit exceeded: " + rel.string(), 4);
    total += e.file_size();
    if (total > 1024ULL * 1024 * 1024 || hashes.size() >= 19999)
      throw Failure("Release exceeds the configured Pages size or file budget.",
                    4);
    hashes[rel.generic_string()] = sha(e.path());
    if ((e.path().extension() != ".html" && e.path().extension() != ".css") ||
        rel.string().contains("/runtime/"))
      continue;
    string s = read(e.path());
    const auto &pattern = e.path().extension() == ".css" ? css_resource : attr;
    for (std::sregex_iterator it(s.begin(), s.end(), pattern), end; it != end;
         ++it) {
      string url = (*it)[1];
      if (url.starts_with('#')) {
        if (url.size() > 1 &&
            s.find("id=\"" + url.substr(1) + "\"") == string::npos)
          throw Failure("Missing fragment in " + rel.string() + ": " + url, 4);
        continue;
      }
      if (url.starts_with("https://") || url.starts_with("data:") ||
          url.starts_with('?'))
        continue;
      url = url.substr(0, url.find_first_of("?#"));
      string decoded;
      for (size_t j = 0; j < url.size(); j++) {
        if (url[j] == '%' && j + 2 < url.size()) {
          decoded += char(std::stoi(url.substr(j + 1, 2), nullptr, 16));
          j += 2;
        } else
          decoded += url[j];
      }
      path target = e.path().parent_path() / decoded;
      if (fs::is_directory(target))
        target /= "index.html";
      if (!inside(target, out) || !fs::is_regular_file(target))
        throw Failure("Broken link in " + rel.string() + ": " + url, 4);
    }
  }
  if (inventory) {
    if (json::parse(read(out / "release.json")) != hashes)
      throw Failure("Release checksums differ.", 4);
  } else
    write(out / "release.json", hashes.dump(2) + "\n");
}
#include "release.hpp"
void recover(const path &root) {
  path tx = root / ".web/transaction", journal = tx / "journal.json";
  if (!fs::exists(tx))
    return;
  if (fs::exists(journal) && !fs::exists(tx / "done")) {
    auto entries = json::parse(read(journal));
    for (auto &j : entries) {
      path live = root / j.at("live").get<string>(),
           old = tx / j.at("old").get<string>(),
           fresh = tx / j.at("fresh").get<string>();
      if (fs::exists(old)) {
        fs::remove_all(live);
        fs::rename(old, live);
      } else if (!j.at("existed").get<bool>() && !fs::exists(fresh))
        fs::remove_all(live);
    }
  }
  fs::remove_all(tx);
}
void publish_build(const path &root, vector<Record> items,
                   std::optional<Record> candidate = {}) {
  path tx = root / ".web/transaction";
  fs::create_directories(tx);
  try {
    json moves = json::array();
    auto queue = [&](path live, string fresh, string old) {
      moves.push_back({{"live", live.lexically_relative(root).generic_string()},
                       {"fresh", fresh},
                       {"old", old},
                       {"existed", fs::exists(live)}});
    };
    if (candidate) {
      auto &r = *candidate;
      path src = r.dir, dst = tx / "source";
      string manifest = r.blog ? "BLOGBUILD" : "WEBBUILD";
      string data = read(src / manifest);
      if (r.get("id").empty())
        data += "\nid = \"" + r.id + "\"\n";
      write(dst / manifest, data);
      write(dst / "publication.json",
            json{{"published", r.date}}.dump() + "\n");
      if (!r.stats.empty())
        write(dst / "stats.json", r.stats.dump(2));
      if (!r.get("cover").empty())
        copy_file_to(src / r.get("cover"), dst / r.get("cover"));
      for (auto &[name, alt] : r.images)
        copy_file_to(src / name, dst / name);
      for (auto &[key, name] : r.binaries) {
        if (release_asset(name))
          continue;
        if (key == "emscripten") {
          auto parent = path(name).parent_path();
          fs::create_directories(dst / parent);
          fs::copy(src / parent, dst / parent,
                   fs::copy_options::recursive |
                       fs::copy_options::overwrite_existing);
        } else
          copy_file_to(src / name, dst / name);
      }
      r.dir = dst;
      items.push_back(r);
      queue(root / "content" / r.group() / r.id, "source", "old-source");
    }
    render(root, tx / "output", items);
    verify(tx / "output", false);
    queue(root / "dist", "output", "old-output");
    write(tx / "journal.tmp", moves.dump());
    fs::rename(tx / "journal.tmp", tx / "journal.json");
    for (auto &m : moves) {
      path live = root / m.at("live").get<string>();
      fs::create_directories(live.parent_path());
      if (fs::exists(live))
        fs::rename(live, tx / m.at("old").get<string>());
      fs::rename(tx / m.at("fresh").get<string>(), live);
    }
    write(tx / "done", "");
    recover(root);
  } catch (...) {
    recover(root);
    throw;
  }
}
json fetch_json(const string &url, const path &dest) {
  pid_t pid = fork();
  if (pid < 0)
    throw Failure("Cannot start curl.", 5);
  if (pid == 0) {
    execlp("curl", "curl", "-fsSL", "--max-time", "10", "-o", dest.c_str(),
           url.c_str(), static_cast<char *>(nullptr));
    _exit(127);
  }
  int status = 0;
  if (waitpid(pid, &status, 0) < 0 || status != 0)
    throw Failure("Repository request failed.", 5);
  return json::parse(read(dest));
}
void refresh(const path &root, const string &id) {
  bool failed = false, matched = false;
  for (auto &r : library(root)) {
    if (r.blog || (!id.empty() && id != r.id))
      continue;
    matched = true;
    string repo = r.get("repo");
    if (repo.empty())
      continue;
    try {
      size_t slash = repo.find('/', 8);
      string host = repo.substr(8, slash - 8), name = repo.substr(slash + 1);
      bool gitlab = host == "gitlab.com", github = host == "github.com";
      if (gitlab)
        for (size_t i = 0; (i = name.find('/', i)) != string::npos; i += 3)
          name.replace(i, 1, "%2F");
      string base = gitlab ? "https://gitlab.com/api/v4/projects/" + name
                           : (github ? "https://api.github.com/repos/"
                                     : "https://codeberg.org/api/v1/repos/") +
                                 name;
      path cache = root / ".web/response.json";
      string now = utc();
      auto metric = [&](string key, string value) {
        r.stats[key] = {{"value", value}, {"checked", now}};
      };
      auto persist = [&] {
        write(r.dir / "stats.tmp", r.stats.dump(2));
        fs::rename(r.dir / "stats.tmp", r.dir / "stats.json");
      };
      auto project = fetch_json(base, cache);
      metric("Stars", std::to_string(
                          project.at(gitlab ? "star_count" : "stargazers_count")
                              .get<long long>()));
      persist();
      string branch = project.at("default_branch");
      string query =
          base + (gitlab ? "/repository/commits?ref_name=" : "/commits?sha=") +
          urlpath(branch) +
          (host == "codeberg.org" ? "&limit=50" : "&per_page=50");
      size_t total = 0;
      for (int page = 1; page <= 10; page++) {
        auto rows = fetch_json(query + "&page=" + std::to_string(page), cache);
        if (!rows.is_array())
          throw Failure("Invalid commit list.", 5);
        if (page == 1 && !rows.empty()) {
          auto row = rows[0];
          metric(
              "Latest commit",
              gitlab
                  ? row.at("committed_date").get<string>()
                  : row.at("commit").at("committer").at("date").get<string>());
          persist();
        }
        total += rows.size();
        if (rows.empty()) {
          metric("Commits", std::to_string(total));
          persist();
          break;
        }
      }
    } catch (const std::exception &e) {
      std::cerr << r.id << ": " << e.what() << "\n";
      failed = true;
    }
  }
  if (!id.empty() && !matched)
    throw Failure("Unknown project: " + id);
  if (failed)
    throw Failure("Some statistics could not be refreshed.", 5);
}
string help() {
  return "web edit blog ID DIR\nweb new game|app|blog DIR\nweb check "
         "[DIR]\nweb make [DIR] "
         "[--dry-run] [--update]\nweb build\nweb verify\nweb release\nweb "
         "stats refresh [ID]\nweb help [COMMAND]\nweb --version\n";
}
int run(vector<string> args) {
  if (args.empty() || args[0] == "--help" ||
      (args[0] == "help" && args.size() == 1)) {
    std::cout << help();
    return 0;
  }
  if (args[0] == "help" || args.back() == "--help") {
    const string name = args[0] == "help" ? args.at(1) : args[0];
    static const Mapping descriptions = {
        {"new",
         "Create a game, app or blog template in an unused work directory."},
        {"edit", "Copy a published blog post by stable ID into a new work "
                 "directory. Save edits using web make DIR --update."},
        {"check", "Validate the manifest, binary targets and local resources."},
        {"make", "Import one manifest. Use --dry-run to inspect changes and "
                 "--update to replace an existing ID."},
        {"build", "Rebuild dist/ offline from the permanent content library."},
        {"verify",
         "Verify the release inventory, checksums and internal page links."},
        {"release",
         "Stage the verified dist/ snapshot for branch-based GitHub Pages."},
        {"stats", "Fetch repository activity using curl. Cached metrics "
                  "survive network failures."}};
    if (!descriptions.contains(name))
      throw Failure("Unknown command: " + name);
    std::istringstream lines(help());
    string syntax;
    while (std::getline(lines, syntax))
      if (syntax == "web " + name || syntax.starts_with("web " + name + " "))
        std::cout << syntax << "\n";
    std::cout << descriptions.at(name) << "\n";
    return 0;
  }
  string cmd = args.front();
  args.erase(args.begin());
  if (cmd == "--version") {
    std::cout << "web 1.0 (build format 1)\n";
    return 0;
  }
  path root = fs::current_path();
  while (!fs::exists(root / "web.site")) {
    if (root == root.root_path())
      throw Failure("No web.site found.");
    root = root.parent_path();
  }
  std::istringstream cfg(read(root / "web.site"));
  string line;
  while (std::getline(cfg, line)) {
    auto eq = line.find('=');
    if (eq == string::npos)
      continue;
    string key = trim(line.substr(0, eq)), v = scalar(line.substr(eq + 1));
    if (key == "title")
      site_title = v;
    if (key == "featured")
      featured = v;
    if (key == "theme")
      initial_theme = v;
    if (key == "language" && v != "en")
      throw Failure("The site language is English.");
  }
  Lock lock(root);
  recover(root);
  if (cmd == "release" && args.empty()) {
    stage_release(root);
    return 0;
  }
  if (cmd == "build" && args.empty()) {
    publish_build(root, library(root));
    std::cout << "Built dist/\n";
    return 0;
  }
  if (cmd == "verify" && args.empty()) {
    verify(root / "dist");
    std::cout << "Release verified.\n";
    return 0;
  }
  if (cmd == "stats" && !args.empty() && args.front() == "refresh" &&
      args.size() <= 2) {
    refresh(root, args.size() == 2 ? args[1] : "");
    return 0;
  }
  bool dry = cmd == "make" && std::erase(args, "--dry-run"),
       update = cmd == "make" && std::erase(args, "--update");
  bool fresh = cmd == "new" && args.size() == 2;
  bool edit = cmd == "edit" && args.size() == 3 && args[0] == "blog";
  if (!edit && !fresh &&
      !((cmd == "make" || cmd == "check") && args.size() <= 1))
    throw Failure(help());
  path dir = fs::weakly_canonical(
      args.empty() ? fs::current_path() : fs::absolute(path(args.back())));
  if (!inside(dir, root) || dir == root)
    throw Failure("Use a work directory inside the site.");
  for (string protected_dir :
       {"content", "dist", ".web", ".git", "theme", "tools", "vendor"})
    if (inside(dir, root / protected_dir))
      throw Failure("Use a separate work directory.");
  if (edit) {
    if (!std::regex_match(args[1], std::regex("[a-z0-9]+(-[a-z0-9]+)*")))
      throw Failure("Invalid blog ID.");
    path source = root / "content/blog" / args[1];
    if (!fs::is_regular_file(source / "BLOGBUILD"))
      throw Failure("Unknown blog ID: " + args[1], 3);
    auto post = parse(source);
    if (post.id != args[1])
      throw Failure("Blog ID does not match its directory.");
    string manifest = read(source / "BLOGBUILD");
    if (post.get("id").empty())
      manifest += "\nid = \"" + post.id + "\"\n";
    if (!fs::create_directories(dir))
      throw Failure("Destination already exists.", 3);
    try {
      write(dir / "BLOGBUILD", manifest);
    } catch (...) {
      fs::remove_all(dir);
      throw;
    }
    std::cout << "Editing " << post.id << ". Apply changes with web make "
              << dir << " --update.\n";
    return 0;
  }
  if (fresh) {
    string type = args[0];
    if (type != "game" && type != "app" && type != "blog")
      throw Failure("Expected game, app or blog.");
    if (fs::exists(dir))
      throw Failure("Destination already exists.", 3);
    write(dir / (type == "blog" ? "BLOGBUILD" : "WEBBUILD"),
          "title {Untitled}\n" +
              (type == "blog" ? string() : "type = \"" + type + "\"\n") +
              "body {Write your description here.}\n");
    std::cout << "Created " << dir << "\n";
    return 0;
  }
  auto r = parse(dir);
  if (cmd == "check") {
    std::cout << "Valid: " << r.id << "\n";
    return 0;
  }
  auto items = library(root);
  auto existing =
      std::find_if(items.begin(), items.end(), [&](const Record &old) {
        return old.id == r.id && old.blog == r.blog;
      });
  if ((existing != items.end()) != update)
    throw Failure(update ? "Unknown update target."
                         : "ID already exists. Use --update.",
                  3);
  if (dry) {
    auto assets = [](const Record &item) {
      std::set<string> names;
      if (!item.get("cover").empty())
        names.insert(item.get("cover"));
      for (auto &image : item.images)
        names.insert(image.first);
      for (auto &[key, name] : item.binaries) {
        if (release_asset(name))
          continue;
        if (key != "emscripten") {
          names.insert(name);
          continue;
        }
        for (auto &e : fs::recursive_directory_iterator(
                 item.dir / path(name).parent_path()))
          if (e.is_regular_file())
            names.insert(
                e.path().lexically_relative(item.dir).generic_string());
      }
      return names;
    };
    auto old = update ? assets(*existing) : std::set<string>();
    for (auto &name : assets(r)) {
      string action = "Add";
      if (old.erase(name)) {
        action =
            sha(r.dir / name) == sha(existing->dir / name) ? "Keep" : "Change";
      }
      std::cout << action << " " << name << " (" << fs::file_size(r.dir / name)
                << " bytes)\n";
    }
    for (auto &name : old)
      std::cout << "Remove " << name << "\n";
  }
  r.date = update ? existing->date : utc();
  if (update) {
    r.stats = existing->stats;
    for (auto &[key, name] : existing->binaries)
      if (!r.binaries.contains(key))
        std::cout << "Remove " << key << "\n";
    items.erase(existing);
  }
  std::cout << (update ? "Update /" : "Create /") << r.route() << "\n";
  for (auto &[key, name] : r.binaries)
    std::cout << key << "  " << name << "  "
              << (release_asset(name)
                      ? "GitHub Release"
                      : std::to_string(fs::file_size(dir / name)) + " bytes")
              << "\n";
  if (!dry) {
    publish_build(root, items, r);
    std::cout << "Imported content/" << r.route() << " and rebuilt dist/.\n";
  }
  return 0;
}
int main(int argc, char **argv) {
  try {
    return run({argv + 1, argv + argc});
  } catch (const Failure &e) {
    std::cerr << e.what() << "\n";
    return e.code;
  } catch (const std::exception &e) {
    std::cerr << "Build failed: " << e.what() << "\n";
    return 4;
  }
}
