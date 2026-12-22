#ifndef PORTFOLIO_GEOMETRY_HPP
#define PORTFOLIO_GEOMETRY_HPP

#include <algorithm>
#include <cmath>

namespace portfolio {

struct Vec2 final {
  float x{};
  float y{};

  friend constexpr Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
  friend constexpr Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
  friend constexpr Vec2 operator*(Vec2 a, float scale) { return {a.x * scale, a.y * scale}; }
  friend constexpr bool operator==(Vec2, Vec2) = default;

  [[nodiscard]] float length() const { return std::sqrt(x * x + y * y); }
};

// A unit quaternion, xi + yj + zk + w, for an orientation. Turns compose by
// multiplication, so any orientation is reachable and none is special.
struct Quaternion final {
  float x{};
  float y{};
  float z{};
  float w{1.0F};

  // The turn about an axis in the plane of the screen by twice the arctangent of
  // half its length. For the small turns of a drag, that is its length in radians.
  [[nodiscard]] static Quaternion turn(Vec2 axis) {
    return Quaternion{.x = 0.5F * axis.x, .y = 0.5F * axis.y}.normalized();
  }

  // The turn b, then the turn a.
  friend constexpr Quaternion operator*(Quaternion a, Quaternion b) {
    return {.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            .y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            .z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            .w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
  }

  [[nodiscard]] constexpr float dot(Quaternion other) const {
    return x * other.x + y * other.y + z * other.z + w * other.w;
  }

  [[nodiscard]] Quaternion normalized() const {
    const auto scale = 1.0F / std::sqrt(dot(*this));
    return {.x = x * scale, .y = y * scale, .z = z * scale, .w = w * scale};
  }

  // Part of the way toward another orientation, along the shorter arc.
  [[nodiscard]] Quaternion toward(Quaternion target, float fraction) const {
    const auto far = std::copysign(fraction, dot(target));
    const auto near = 1.0F - fraction;
    return Quaternion{.x = x * near + target.x * far,
                      .y = y * near + target.y * far,
                      .z = z * near + target.z * far,
                      .w = w * near + target.w * far}
        .normalized();
  }
};

[[nodiscard]] constexpr float smoothstep(float edge0, float edge1, float value) {
  const auto t = std::clamp((value - edge0) / (edge1 - edge0), 0.0F, 1.0F);
  return t * t * (3.0F - 2.0F * t);
}

} // namespace portfolio

#endif
