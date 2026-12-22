#ifndef PORTFOLIO_RESOLUTION_HPP
#define PORTFOLIO_RESOLUTION_HPP

#include <algorithm>
#include <cmath>

namespace portfolio {

// Lowers the render scale while frames arrive slowly and raises it again while
// they arrive quickly, but never back to a scale that was too slow until the
// canvas resizes.
class Resolution final {
public:
  [[nodiscard]] float scale() const { return scale_; }

  // A new canvas size gets a fresh chance at full resolution.
  void forget() { ceiling_ = 1.0F; }

  // Notes the time since the last frame, in seconds, and reports whether the
  // scale changed.
  [[nodiscard]] bool adapt(double interval) {
    // Longer pauses are hidden tabs, not slow frames.
    if (interval <= 0.0 || interval > 0.25) {
      return false;
    }
    average_ = std::lerp(average_, interval, 0.05);
    since_check_ += interval;
    if (since_check_ < seconds_between_checks) {
      return false;
    }
    since_check_ = 0.0;

    auto next = scale_;
    if (average_ > slow_frame) {
      ceiling_ = 0.97F * scale_;
      next = std::max(minimum_scale, 0.85F * scale_);
    } else if (average_ < fast_frame) {
      next = std::min(ceiling_, 1.08F * scale_);
    }
    if (std::abs(next - scale_) < 0.01F) {
      return false;
    }
    scale_ = next;
    return true;
  }

private:
  static constexpr auto slow_frame = 1.0 / 50.0;
  static constexpr auto fast_frame = 1.0 / 58.0;
  static constexpr auto minimum_scale = 0.5F;
  // Long enough for a change to show in the average.
  static constexpr auto seconds_between_checks = 1.5;

  float scale_{1.0F};
  float ceiling_{1.0F};
  double average_{1.0 / 60.0};
  double since_check_{};
};

} // namespace portfolio

#endif
