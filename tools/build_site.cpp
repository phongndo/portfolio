// Puts the site together from the files in web/ and the compiled bundle.
//
// Files the page loads are named after their content and cached for a year, so
// a deploy costs a returning visitor only what changed. The stylesheet goes
// into the page itself, so the text is drawn as soon as the page arrives.

#include "markup.hpp"
#include "sha256.hpp"

#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

namespace fs = std::filesystem;

[[nodiscard]] std::string read(const fs::path &path) {
  std::ifstream file{path, std::ios::binary};
  if (!file) {
    throw std::runtime_error{std::format("Unable to read {}", path.string())};
  }
  return {std::istreambuf_iterator{file}, {}};
}

void write(const fs::path &path, std::string_view content) {
  fs::create_directories(path.parent_path());
  std::ofstream file{path, std::ios::binary};
  if (!(file << content)) {
    throw std::runtime_error{std::format("Unable to write {}", path.string())};
  }
}

class Site final {
public:
  explicit Site(fs::path root) : root_{std::move(root)} { fs::remove_all(root_); }

  // Has every later file say one thing in place of another.
  void define(std::string from, std::string to) {
    definitions_.emplace_back(std::move(from), std::move(to));
  }

  [[nodiscard]] std::string fill_in(std::string text) const {
    for (const auto &[from, to] : definitions_) {
      portfolio::replace_all(text, from, to);
    }
    return text;
  }

  void add(std::string_view name, std::string_view content) const { write(root_ / name, content); }

  // Adds a file under a name that changes with its content, and has later files
  // refer to it by that name.
  void add_asset(const fs::path &source, std::string_view content) {
    const auto hash = portfolio::hex(portfolio::sha256(content)).substr(0, 10);
    const auto name =
        std::format("assets/{}.{}{}", source.stem().string(), hash, source.extension().string());
    add(name, content);
    define(source.string(), "/" + name);
  }

private:
  fs::path root_;
  std::vector<std::pair<std::string, std::string>> definitions_;
};

struct Paths final {
  // The pages, the compiled bundle, and where the site goes.
  fs::path web;
  fs::path bundle;
  fs::path output;
};

void build(const Paths &paths, std::string_view updated) {
  const auto &[web, bundle, output] = paths;
  Site site{output};
  site.define("@UPDATED@", std::string{updated});
  site.define("@YEAR@", std::string{updated.substr(0, 4)});

  for (const auto *font : {"commit-mono.woff2", "commit-mono-bold.woff2"}) {
    site.add_asset(fs::path{"/fonts"} / font, read(web / "fonts" / font));
  }
  site.add_asset("/portfolio.wasm", read(bundle / "portfolio.wasm"));
  auto script = read(bundle / "portfolio.js");
  portfolio::replace_all(script, "\"portfolio.wasm\"", "\"/portfolio.wasm\"");
  site.add_asset("/portfolio.js", site.fill_in(std::move(script)));

  const auto style = portfolio::minify_css(site.fill_in(read(web / "styles.css")));
  site.define(R"(<link rel="stylesheet" href="/styles.css" />)",
              std::format("<style>{}</style>", style));
  site.define("@STYLE_HASH@", portfolio::base64(portfolio::sha256(style)));

  for (const auto *page : {"index.html", "404.html"}) {
    site.add(page, site.fill_in(portfolio::minify_html(read(web / page))));
  }
  for (const auto *file : {"_headers", "llms.txt", "robots.txt", "sitemap.xml"}) {
    site.add(file, site.fill_in(read(web / file)));
  }
  // The text file with a long name proves to IndexNow search engines that
  // update notices, which the deploy workflow sends, come from this site.
  for (const auto *file :
       {"favicon.svg", "favicon.png", "apple-touch-icon.png", "og.jpg",
        "e7c1deba55693f3543af19e2815bbff3.txt", "fonts/commit-mono.LICENSE.txt"}) {
    site.add(file, read(web / file));
  }
}

} // namespace

int main(int argc, char **argv) try {
  const std::vector<std::string> arguments(argv + 1, argv + argc);
  if (arguments.size() != 4) {
    std::println(stderr, "usage: build_site <web> <bundle> <output> <time of the last update>");
    return EXIT_FAILURE;
  }
  build({.web = arguments[0], .bundle = arguments[1], .output = arguments[2]}, arguments[3]);
} catch (const std::exception &error) {
  std::fputs(error.what(), stderr);
  return EXIT_FAILURE;
}
