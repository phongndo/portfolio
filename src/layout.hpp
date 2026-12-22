#ifndef PORTFOLIO_LAYOUT_HPP
#define PORTFOLIO_LAYOUT_HPP

#include "geometry.hpp"

#include <algorithm>
#include <cmath>

namespace portfolio {

// The canvas and the text over it as the page lays them out, in CSS pixels from
// the canvas's upper left.
struct Viewport final {
  float width{1.0F};
  float height{1.0F};
  float pixel_ratio{1.0F};
  // The right edge of the left-aligned text.
  float text_right{};
  // The room between the name and the text below it, before any scrolling.
  float name_bottom{};
  float text_top{};
};

// The canvas's drawing buffer, in device pixels.
struct Extent final {
  int width{};
  int height{};

  friend constexpr bool operator==(Extent, Extent) = default;

  // The size that covers the viewport at the render scale, within a budget that
  // still fits a 5K display at its full pixel ratio.
  [[nodiscard]] static Extent cover(const Viewport &viewport, float render_scale) {
    constexpr auto maximum_pixel_ratio = 2.0F;
    constexpr auto maximum_pixels = 16'000'000.0F;
    constexpr auto maximum_side = 8192.0F;

    const auto ratio = std::clamp(viewport.pixel_ratio, 1.0F, maximum_pixel_ratio);
    const auto pixels = viewport.width * viewport.height * ratio * ratio;
    const auto scale = render_scale * ratio * std::sqrt(std::min(1.0F, maximum_pixels / pixels));
    const auto side = [=](float length) {
      return static_cast<int>(std::clamp(length * scale + 0.5F, 1.0F, maximum_side));
    };
    return {.width = side(viewport.width), .height = side(viewport.height)};
  }
};

// Where the sculpture sits: in the larger of the two spaces that the text leaves
// free, beside it or between it and the name, and no larger than fits there.
// When the text does not fit under the sculpture, it scrolls over it.
struct Placement final {
  // Whether the sculpture is above the text instead of beside it.
  bool above{};
  // The center, in CSS pixels from the canvas's upper left, and the radius.
  Vec2 center;
  float radius{};

  [[nodiscard]] static Placement arrange(const Viewport &viewport) {
    const auto [width, height, pixel_ratio, text_right, name_bottom, text_top] = viewport;
    const auto beside = width - text_right;
    const auto between = text_top - name_bottom;
    if (std::min(between, width) > std::min(beside, height)) {
      return {.above = true,
              .center = {.x = 0.5F * width, .y = 0.5F * (name_bottom + text_top)},
              .radius = std::min(0.4F * width, 0.46F * between)};
    }
    // With room to spare, it sits a little right of the middle.
    const auto radius = std::max(1.0F, std::min(0.326F * height, 0.42F * beside));
    const auto shift = std::clamp(0.45F * beside - radius, 0.0F, 0.02F * width);
    return {.center = {.x = text_right + 0.5F * beside + shift, .y = 0.5F * height},
            .radius = radius};
  }

  // The focal length, in half heights of the canvas, that shows the sculpture at
  // its radius. The sculpture is cut to a unit sphere, which from the shader's
  // camera at distance d spans an angle whose tangent is 1 / sqrt(d^2 - 1).
  [[nodiscard]] float focal(const Viewport &viewport) const {
    constexpr auto camera_distance = 3.3F;
    return 2.0F * radius / viewport.height * std::sqrt(camera_distance * camera_distance - 1.0F);
  }

  [[nodiscard]] bool covers(Vec2 point) const { return (point - center).length() < radius; }
};

} // namespace portfolio

#endif
