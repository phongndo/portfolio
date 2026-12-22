#ifndef PORTFOLIO_RENDERER_HPP
#define PORTFOLIO_RENDERER_HPP

#include "geometry.hpp"
#include "gesture.hpp"
#include "graphics.hpp"
#include "layout.hpp"
#include "resolution.hpp"
#include "turntable.hpp"

namespace portfolio {

// Draws the sculpture behind the page. The page reports what happens to it and
// asks for frames; between events that change the picture, no frames are drawn.
class Renderer final {
public:
  // Starts the scene's motion some seconds in.
  [[nodiscard]] static graphics::Result<Renderer> create(const char *canvas, double start);

  void resize(const Viewport &viewport);
  // How far the page has scrolled, in viewport heights.
  void scroll(float distance);
  // Holds the scene still, for visitors who prefer reduced motion. They can
  // still turn the sculpture.
  void hold_still(bool still);

  // Follows the pointers that may turn the sculpture, in CSS pixels from the
  // canvas's upper left.
  bool press(Gesture::Pointer pointer, Vec2 at, Touchdown touchdown);
  void move(Gesture::Pointer pointer, Vec2 at);
  void lift(Gesture::Pointer pointer, bool cancelled);
  [[nodiscard]] bool held() const { return gesture_.holding(); }
  [[nodiscard]] bool covers(Vec2 at) const { return placement_.covers(at); }
  // Whether a drag from a point may turn the sculpture, or is left to the text.
  [[nodiscard]] bool turnable(Vec2 at) const {
    return placement_.above || at.x > viewport_.text_right;
  }

  // Draws if there is something new to see, given the time in milliseconds, and
  // reports whether to ask for another frame.
  [[nodiscard]] bool frame(double now);

private:
  Renderer(graphics::Context context, double start);

  void fit_canvas();
  void draw() const;

  graphics::Context context_;
  graphics::Program program_;
  graphics::UniformBuffer uniforms_;

  Viewport viewport_;
  Extent extent_;
  Placement placement_;
  Resolution resolution_;
  Turntable turntable_;
  Gesture gesture_;

  // The scene's time in seconds.
  double time_;
  // When the page last offered a frame and when the scene last moved, in milliseconds.
  double last_frame_{};
  double last_step_{};
  float scroll_{};
  bool still_{};
  // Something other than the motion changed since the last draw.
  bool stale_{true};
};

} // namespace portfolio

#endif
