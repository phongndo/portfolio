// Checks the parts of the site that do not need a browser. What the compiler
// can work out is checked as it compiles.

#include "geometry.hpp"
#include "gesture.hpp"
#include "glsl.hpp"
#include "layout.hpp"
#include "markup.hpp"
#include "resolution.hpp"
#include "sha256.hpp"
#include "turntable.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <print>
#include <source_location>

namespace {

using namespace portfolio;

static_assert(hex(sha256("")) ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
static_assert(hex(sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")) ==
              "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
static_assert(base64(sha256("abc")) == "ungWv48Bz+pBQUDeXa4iI7ADYaOWF3qctBD/YfIAFa0=");

static_assert(minify_html("<p>\n  a\n  <b>c</b>\n</p>\n<p>") == "<p>\na\n<b>c</b></p><p>");
static_assert(
    minify_css("/* x */\na b,\nc {\n  top: calc(1px + 2px);\n  content: \"; \" / \"\";\n}\n") ==
    "a b,c{top:calc(1px + 2px);content:\"; \" / \"\"}");
static_assert(glsl::minify("#version 300 es\n\n// x\nfloat a = b - -c; // y\nreturn a;\n") ==
              "#version 300 es\nfloat a=b- -c;return a;");

int failures = 0;

void check(bool passed, std::source_location at = std::source_location::current()) {
  if (!passed) {
    std::println(stderr, "{}:{}: check failed", at.file_name(), at.line());
    ++failures;
  }
}

bool near(float a, float b) { return std::abs(a - b) < 0.02F; }

// How far, in radians, one orientation is from another.
float angle(Quaternion a, Quaternion b) {
  return 2.0F * std::acos(std::min(1.0F, std::abs(a.dot(b))));
}

void test_layout() {
  // A 5K display gets every pixel, and nothing gets more than the budget.
  check(Extent::cover({.width = 2560, .height = 1440, .pixel_ratio = 2}, 1.0F) ==
        Extent{.width = 5120, .height = 2880});
  const auto huge = Extent::cover({.width = 6000, .height = 4000, .pixel_ratio = 2}, 1.0F);
  check(huge.width * huge.height <= 16'100'000);
  check(Extent::cover({.width = 1000, .height = 500, .pixel_ratio = 1}, 0.5F) ==
        Extent{.width = 500, .height = 250});

  const auto beside = Placement::arrange(
      {.width = 1430, .height = 890, .text_right = 565, .name_bottom = 90, .text_top = 135});
  check(!beside.above && near(beside.center.y, 445.0F));
  check(beside.covers(beside.center) && !beside.covers({.x = 565.0F, .y = 445.0F}));

  const auto above = Placement::arrange(
      {.width = 380, .height = 834, .text_right = 350, .name_bottom = 80, .text_top = 468});
  check(above.above && near(above.center.x, 190.0F));

  // In a window of any shape, the sculpture stays inside it and off the text.
  for (const auto width : {310.0F, 560.0F, 760.0F, 1000.0F, 1920.0F, 3430.0F}) {
    for (const auto height : {310.0F, 660.0F, 1000.0F, 1900.0F}) {
      for (const auto text_right : {0.6F * width, width - 30.0F}) {
        const auto text_top = 80.0F + 0.4F * height;
        const auto [is_above, center, radius] = Placement::arrange({.width = width,
                                                                    .height = height,
                                                                    .text_right = text_right,
                                                                    .name_bottom = 80.0F,
                                                                    .text_top = text_top});
        check(radius > 0.0F && center.x + radius <= width);
        check(is_above ? center.x >= radius && center.y - radius >= 80.0F &&
                             center.y + radius <= text_top
                       : center.x - radius >= text_right && center.y >= radius);
      }
    }
  }
}

void test_turntable() {
  constexpr auto step = 1.0F / 60.0F;
  const auto drag = [](Turntable &turntable, int frames) {
    turntable.grab();
    for (auto i = 0; i < frames; ++i) {
      turntable.drag({.x = 10.0F});
      turntable.advance(step, true);
    }
  };
  const auto settle = [](Turntable &turntable, bool coasting) {
    auto frames = 0;
    for (; turntable.turning() && frames < 10'000; ++frames) {
      turntable.advance(step, coasting);
    }
    return frames;
  };
  const auto start = Turntable{}.orientation();

  // At rest, nothing turns.
  Turntable still;
  check(!still.turning() && !still.advance(step, true));

  // Let go, it coasts further than it was dragged, and then stops.
  Turntable coasting;
  drag(coasting, 10);
  coasting.release();
  const auto frames = settle(coasting, true);
  check(frames > 60 && frames < 600);

  // Without coasting, and when the browser takes over, it stops where it was left.
  Turntable reduced;
  drag(reduced, 10);
  reduced.release();
  settle(reduced, false);
  Turntable stopped;
  drag(stopped, 10);
  stopped.stop();
  settle(stopped, true);
  check(near(angle(start, reduced.orientation()), 0.7F));
  check(near(angle(reduced.orientation(), stopped.orientation()), 0.0F));
  check(angle(start, coasting.orientation()) > angle(start, reduced.orientation()));
}

void test_gesture() {
  // A sideways swipe takes hold; a vertical one is left to scroll.
  Turntable turntable;
  Gesture swipe;
  check(swipe.press(1, {}, Touchdown::beside, turntable) && !swipe.holding());
  check(!swipe.press(2, {}, Touchdown::on_sculpture, turntable));
  swipe.move(1, {.x = 6.0F}, turntable);
  check(!swipe.holding() && !turntable.turning());
  swipe.move(1, {.x = 20.0F, .y = 5.0F}, turntable);
  check(swipe.holding() && turntable.turning());
  swipe.lift(2, false, turntable);
  check(swipe.holding());
  swipe.lift(1, false, turntable);
  check(!swipe.holding());

  Turntable untouched;
  Gesture scroll;
  check(scroll.press(1, {}, Touchdown::beside, untouched));
  scroll.move(1, {.x = 5.0F, .y = 40.0F}, untouched);
  scroll.lift(1, true, untouched);
  check(!scroll.holding() && !untouched.turning());

  Gesture grab;
  check(grab.press(1, {}, Touchdown::on_sculpture, untouched) && grab.holding());
}

void test_resolution() {
  struct Pace final {
    int frames_per_second;
    int seconds;
  };
  const auto run = [](Resolution &resolution, Pace pace) {
    for (auto frame = 0; frame < pace.frames_per_second * pace.seconds; ++frame) {
      static_cast<void>(resolution.adapt(1.0 / pace.frames_per_second));
    }
    return resolution.scale();
  };
  Resolution resolution;
  check(run(resolution, {.frames_per_second = 60, .seconds = 10}) == 1.0F);
  check(run(resolution, {.frames_per_second = 25, .seconds = 30}) == 0.5F);
  // It recovers, but not to a scale that was too slow until the canvas resizes.
  check(run(resolution, {.frames_per_second = 60, .seconds = 60}) < 0.6F);
  resolution.forget();
  check(run(resolution, {.frames_per_second = 60, .seconds = 60}) == 1.0F);
  // A hidden tab is not a slow frame.
  check(!resolution.adapt(30.0) && resolution.scale() == 1.0F);
}

} // namespace

int main() try {
  test_layout();
  test_turntable();
  test_gesture();
  test_resolution();
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
} catch (...) {
  return EXIT_FAILURE;
}
