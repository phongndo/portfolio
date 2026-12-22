#ifndef PORTFOLIO_MARKUP_HPP
#define PORTFOLIO_MARKUP_HPP

#include <string>
#include <string_view>

namespace portfolio {

constexpr void replace_all(std::string &text, std::string_view from, std::string_view to) {
  for (auto at = text.find(from); at != text.npos; at = text.find(from, at + to.size())) {
    text.replace(at, from.size(), to);
  }
}

// HTML without indentation and line breaks between tags, which carry no meaning.
[[nodiscard]] constexpr std::string minify_html(std::string_view html) {
  std::string result;
  for (const auto c : html) {
    const auto indenting = result.ends_with('\n') && (c == ' ' || c == '\n');
    if (!indenting) {
      result += c;
    }
  }
  replace_all(result, ">\n<", "><");
  return result;
}

// CSS without comments and the whitespace it does not need.
[[nodiscard]] constexpr std::string minify_css(std::string_view css) {
  constexpr std::string_view tight = "{};,";
  std::string result;
  auto spaced = false;
  while (!css.empty()) {
    // Comments go, and strings stay as they are.
    auto length = std::string_view::size_type{1};
    if (css.starts_with("/*")) {
      css.remove_prefix(css.find("*/") + 2);
      continue;
    }
    if (css.front() == '"') {
      length = css.find('"', 1) + 1;
    }
    const auto token = css.substr(0, length);
    css.remove_prefix(length);
    if (token == " " || token == "\n") {
      spaced = true;
      continue;
    }
    // A space follows a colon in declarations only, where it means nothing.
    const auto joins = result.empty() || tight.contains(result.back()) || result.back() == ':' ||
                       tight.contains(token.front());
    if (spaced && !joins) {
      result += ' ';
    }
    if (token == "}" && result.ends_with(';')) {
      result.pop_back();
    }
    result += token;
    spaced = false;
  }
  return result;
}

} // namespace portfolio

#endif
