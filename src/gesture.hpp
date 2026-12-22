#ifndef PORTFOLIO_GESTURE_HPP
#define PORTFOLIO_GESTURE_HPP

#include "geometry.hpp"
#include "turntable.hpp"

#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>

namespace portfolio {

// Whether a pointer takes hold of the sculpture as it comes down, or only once
// its movement shows that it is not scrolling the page.
enum class Touchdown : std::uint8_t { beside, on_sculpture };

// Tells the drags that turn the sculpture from the touches that scroll the
// page. A finger that lands beside the sculpture takes hold only once it swipes
// sideways; until then its movement is set aside, so a scroll does not nudge
// the sculpture before the browser takes it.
class Gesture final {
public:
  using Pointer = int;

  // Follows a pointer from where it comes down, in CSS pixels, and reports
  // whether it does. Only one pointer at a time turns the sculpture.
  bool press(Pointer pointer, Vec2 at, Touchdown touchdown, Turntable &turntable) {
    if (pointer_) {
      return false;
    }
    pointer_ = pointer;
    start_ = at;
    last_ = at;
    if (touchdown == Touchdown::on_sculpture) {
      grab(turntable);
    }
    return true;
  }

  void move(Pointer pointer, Vec2 at, Turntable &turntable) {
    if (pointer_ != pointer) {
      return;
    }
    if (!holding_) {
      const auto moved = at - start_;
      if (moved.length() <= slop || std::abs(moved.x) <= std::abs(moved.y)) {
        return;
      }
      grab(turntable);
    }
    turntable.drag(at - std::exchange(last_, at));
  }

  // Lets go, or stops the turn if the browser took the gesture over.
  void lift(Pointer pointer, bool cancelled, Turntable &turntable) {
    if (pointer_ != pointer) {
      return;
    }
    pointer_.reset();
    if (std::exchange(holding_, false)) {
      cancelled ? turntable.stop() : turntable.release();
    }
  }

  [[nodiscard]] bool holding() const { return holding_; }

private:
  // How far, in CSS pixels, a finger moves before its direction counts.
  static constexpr auto slop = 10.0F;

  void grab(Turntable &turntable) {
    holding_ = true;
    turntable.grab();
  }

  std::optional<Pointer> pointer_;
  Vec2 start_;
  Vec2 last_;
  bool holding_{};
};

} // namespace portfolio

#endif
