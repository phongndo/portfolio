#ifndef PORTFOLIO_GLSL_HPP
#define PORTFOLIO_GLSL_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace portfolio::glsl {

// GLSL without its comments and the whitespace it does not need.
[[nodiscard]] consteval std::string minify(std::string_view source) {
  constexpr auto is_word = [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
  };
  // Words run together without a space, and so do "- -" and "+ +".
  constexpr auto must_separate = [is_word](char a, char b) {
    return (is_word(a) && is_word(b)) || (a == b && (a == '-' || a == '+'));
  };

  std::string result;
  while (!source.empty()) {
    const auto end = std::min(source.find('\n'), source.size());
    const auto line = source.substr(0, std::min(source.find("//"), end));
    source.remove_prefix(std::min(end + 1, source.size()));

    // A directive keeps its line to itself.
    if (line.starts_with('#')) {
      result.append(line).push_back('\n');
      continue;
    }
    auto spaced = true;
    for (const auto c : line) {
      if (c == ' ') {
        spaced = true;
        continue;
      }
      if (spaced && !result.empty() && must_separate(result.back(), c)) {
        result.push_back(' ');
      }
      result.push_back(c);
      spaced = false;
    }
  }
  return result;
}

// The minified text of a shader, null-terminated, worked out by the compiler so
// that only the text itself ships.
template <const auto &Source>
inline constexpr auto minified = [] consteval {
  constexpr std::string_view source{Source.data(), Source.size()};
  std::array<char, minify(source).size() + 1> text{};
  std::ranges::copy(minify(source), text.begin());
  return text;
}();

} // namespace portfolio::glsl

#endif
