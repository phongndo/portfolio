#include "page.hpp"
#include "renderer.hpp"

#include <utility>

#include <emscripten/console.h>
#include <emscripten/em_macros.h>
#include <emscripten/emscripten.h>

namespace {

using portfolio::Renderer;
using portfolio::Touchdown;

// Lives as long as the page. The page's events only arrive once main has set it.
Renderer *renderer = nullptr;

} // namespace

// The page's events, as src/page.js passes them on. Lengths are in CSS pixels
// and positions are from the canvas's upper left.
extern "C" {

EMSCRIPTEN_KEEPALIVE bool on_frame(double now) { return renderer->frame(now); }

EMSCRIPTEN_KEEPALIVE void on_resize(float width, float height, float pixel_ratio, float text_right,
                                    float name_bottom, float text_top) {
  renderer->resize({.width = width,
                    .height = height,
                    .pixel_ratio = pixel_ratio,
                    .text_right = text_right,
                    .name_bottom = name_bottom,
                    .text_top = text_top});
}

EMSCRIPTEN_KEEPALIVE void on_scroll(float viewports) { renderer->scroll(viewports); }

EMSCRIPTEN_KEEPALIVE void on_motion_preference(bool reduced) { renderer->hold_still(reduced); }

// A mouse takes hold wherever it may turn the sculpture. A finger has to land
// on the sculpture itself, clear of the text, since the page still scrolls.
EMSCRIPTEN_KEEPALIVE bool on_press(int pointer, float x, float y, bool mouse, bool on_text) {
  const auto holds = mouse || (!on_text && renderer->covers({x, y}));
  return renderer->press(pointer, {x, y}, holds ? Touchdown::on_sculpture : Touchdown::beside);
}

EMSCRIPTEN_KEEPALIVE void on_move(int pointer, float x, float y) {
  renderer->move(pointer, {x, y});
}

EMSCRIPTEN_KEEPALIVE void on_lift(int pointer, bool cancelled) {
  renderer->lift(pointer, cancelled);
}

EMSCRIPTEN_KEEPALIVE bool is_held() { return renderer->held(); }

EMSCRIPTEN_KEEPALIVE bool is_on_sculpture(float x, float y) { return renderer->covers({x, y}); }

EMSCRIPTEN_KEEPALIVE bool is_turnable(float x, float y) { return renderer->turnable({x, y}); }
}

int main() {
  // Each visit starts somewhere in the first quarter hour of the scene's motion.
  constexpr auto longest_start = 900.0;
  auto created = Renderer::create("#background", longest_start * emscripten_random());
  if (!created) {
    emscripten_console_error(created.error());
    return 1;
  }
  static auto running = *std::move(created);
  renderer = &running;
  page_attach();
}
