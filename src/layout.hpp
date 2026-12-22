#ifndef PORTFOLIO_LAYOUT_HPP
#define PORTFOLIO_LAYOUT_HPP

#include "geometry.hpp"

#include <algorithm>
#include <cmath>

namespace portfolio {

// The canvas as the page lays it out, in CSS pixels.
struct Viewport final {
  float width{1.0F};
  float height{1.0F};
  float pixel_ratio{1.0F};
  // The right edge of the left-aligned text column, as a fraction of the width.
  float text_edge{};

  [[nodiscard]] constexpr float aspect() const { return width / height; }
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

// Where the sculpture sits: beside the text on wide screens. On narrow ones the
// text fills the width, so the sculpture sits in the upper half, under the
// name, sized to the width; the text starts below it and scrolls over it.
struct Placement final {
  // From 0 on wide screens to 1 on narrow ones.
  float narrow{};
  // The center, as fractions of the canvas's width and height from its lower left.
  Vec2 center;
  // The focal length of the shader's camera, in half heights of the canvas.
  float focal{};

  [[nodiscard]] static Placement arrange(const Viewport &viewport) {
    constexpr auto focal_length = 2.05F;
    const auto edge = viewport.text_edge;
    const auto narrow = smoothstep(0.62F, 0.80F, edge);
    return {.narrow = narrow,
            .center = {.x = std::lerp(0.5F * (edge + 1.0F) + 0.02F, 0.5F, narrow),
                       .y = std::lerp(0.5F, 0.63F, narrow)},
            .focal = focal_length * std::lerp(1.0F, 1.22F * viewport.aspect(), narrow)};
  }

  // Whether a point, in CSS pixels from the canvas's upper left, is on the
  // sculpture. The sculpture is cut to a unit sphere, which from the shader's
  // camera at distance d spans an angle whose tangent is 1 / sqrt(d^2 - 1).
  [[nodiscard]] bool covers(Vec2 point, const Viewport &viewport) const {
    constexpr auto camera_distance = 3.3F;
    const auto radius = 0.5F * focal / std::sqrt(camera_distance * camera_distance - 1.0F);
    const Vec2 middle{.x = center.x * viewport.width, .y = (1.0F - center.y) * viewport.height};
    return (point - middle).length() < radius * viewport.height;
  }
};

} // namespace portfolio

#endif
