#ifndef PORTFOLIO_TURNTABLE_HPP
#define PORTFOLIO_TURNTABLE_HPP

#include "geometry.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace portfolio {

// Turns the sculpture by hand. A drag turns the target orientation about the
// view's axes: sideways about the vertical, up and down about the horizontal.
// Let go, the target coasts on and slows under friction. The orientation eases
// toward the target, so a turn glides to a stop.
class Turntable final {
public:
  void grab() { held_ = true; }
  void release() { held_ = false; }
  // The browser took the gesture over, so the turn ends here.
  void stop() {
    held_ = false;
    speed_ = {};
  }
  // Moves the hand, in CSS pixels.
  void drag(Vec2 distance) { drag_ = drag_ + distance; }

  // Moves on by some seconds and reports whether the sculpture visibly turned.
  // Without coasting, a turn stops when the drag does.
  bool advance(float seconds, bool coasting) {
    auto distance = std::exchange(drag_, {});
    if (held_) {
      if (seconds > 0.0F) {
        speed_ = speed_ + (distance * (1.0F / seconds) - speed_) * approach(drag_response, seconds);
      }
    } else if (const auto speed = speed_.length(); coasting && speed > resting_speed) {
      speed_ = speed_ * std::min(1.0F, maximum_speed / speed);
      distance = distance + speed_ * seconds;
      speed_ = speed_ * std::exp(-friction * seconds);
    } else {
      speed_ = {};
    }

    const Vec2 axis{.x = distance.y, .y = distance.x};
    target_ = (Quaternion::turn(axis * radians_per_pixel) * target_).normalized();
    const auto before =
        std::exchange(orientation_, orientation_.toward(target_, approach(turn_response, seconds)));
    turned_ = 1.0F - std::abs(orientation_.dot(before)) > 1e-7F;
    return turned_;
  }

  // Whether the sculpture is in hand, coasting, or still easing to a stop.
  [[nodiscard]] bool turning() const {
    return held_ || turned_ || drag_ != Vec2{} || speed_ != Vec2{};
  }

  [[nodiscard]] Quaternion orientation() const { return orientation_; }

private:
  static constexpr auto radians_per_pixel = 0.007F;
  // How quickly, per second, the speed follows the hand, so that a pause before
  // letting go leaves little to coast on, and the orientation its target.
  static constexpr auto drag_response = 25.0F;
  static constexpr auto turn_response = 12.0F;
  // Speeds in CSS pixels per second. Friction takes this fraction per second.
  static constexpr auto maximum_speed = 2500.0F;
  static constexpr auto resting_speed = 4.0F;
  static constexpr auto friction = 1.5F;

  // The part of the way that something with this response covers in that time.
  [[nodiscard]] static float approach(float response, float seconds) {
    return 1.0F - std::exp(-response * seconds);
  }

  // Tipped forward and turned a little to the left.
  Quaternion orientation_ = Quaternion::turn({.x = 0.385F}) * Quaternion::turn({.y = -0.619F});
  Quaternion target_ = orientation_;
  Vec2 drag_;
  Vec2 speed_;
  bool held_{};
  bool turned_{};
};

} // namespace portfolio

#endif
