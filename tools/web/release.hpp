#pragma once
// Branch-based GitHub Pages serves the repository root. Only manage paths in
// the previous release inventory, leaving sources and other site files alone.
void stage_release(const path &root) {
  path out = root / "dist";
  verify(out);
  auto next = json::parse(read(out / "release.json"));
  json previous = json::object();
  if (fs::exists(root / "release.json"))
    previous = json::parse(read(root / "release.json"));
  auto publishable = [](const string &name) {
    path p = name;
    if (p.is_absolute() || p.lexically_normal() != p)
      return false;
    string first = (*p.begin()).string();
    return first == "projects" || first == "assets" || first == "blog" ||
           first == "text" || name == "index.html" || name == "sw.js";
  };
  for (auto &[name, sum] : next.items()) {
    if (!publishable(name))
      continue;
    if (!inside(root / name, root))
      throw Failure("Release path escapes the site.", 4);
    copy_file_to(out / name, root / name);
  }
  for (auto &[name, sum] : previous.items())
    if (publishable(name) && inside(root / name, root) && !next.contains(name))
      fs::remove(root / name);
  copy_file_to(out / "release.json", root / "release.json");
  std::cout << "Staged the verified site in the GitHub Pages publishing "
               "directory. Review and commit the changes.\n";
}
