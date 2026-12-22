#include "renderer.hpp"

#include "glsl.hpp"
#include "page.hpp"

#include <algorithm>
#include <array>
#include <span>
#include <utility>

namespace portfolio {

namespace {

constexpr auto vertex_source = std::to_array<char>({
#embed "shaders/sculpture.vert"
});
constexpr auto fragment_source = std::to_array<char>({
#embed "shaders/sculpture.frag"
});

// The shaders' Scene block, in std140 layout.
struct alignas(16) Scene final {
  Quaternion orientation;
  Vec2 resolution;
  Vec2 center;
  float focal;
  float time;
  float scroll;
  float text_edge;
  float above;
};
static_assert(sizeof(Scene) == 64);

// The scene drifts slowly enough that 60 frames per second show all of it, so
// faster displays skip frames while nobody is turning the sculpture. In
// milliseconds, a little under the interval so that none is skipped at 60 Hz.
constexpr auto drift_interval = 13.0;
// After a pause, such as a hidden tab, the scene moves on by at most this many seconds.
constexpr auto maximum_step = 0.1;
// Once the text has scrolled this far over a sculpture above it, in
// viewport heights, its motion pauses until the visitor scrolls back.
constexpr auto resting_scroll = 0.75F;

} // namespace

graphics::Result<Renderer> Renderer::create(const char *canvas, double start) {
  return graphics::create_context(canvas).transform(
      [start](graphics::Context context) { return Renderer{std::move(context), start}; });
}

Renderer::Renderer(graphics::Context context, double start)
    : context_{std::move(context)},
      program_{graphics::Program::compile(glsl::minified<vertex_source>.data(),
                                          glsl::minified<fragment_source>.data())},
      uniforms_{graphics::UniformBuffer::create()}, time_{start} {}

void Renderer::resize(const Viewport &viewport) {
  viewport_ = viewport;
  placement_ = Placement::arrange(viewport);
  resolution_.forget();
  fit_canvas();
}

void Renderer::scroll(float distance) {
  scroll_ = distance;
  stale_ = true;
}

void Renderer::hold_still(bool still) { still_ = still; }

bool Renderer::press(Gesture::Pointer pointer, Vec2 at, Touchdown touchdown) {
  return gesture_.press(pointer, at, touchdown, turntable_);
}

void Renderer::move(Gesture::Pointer pointer, Vec2 at) { gesture_.move(pointer, at, turntable_); }

void Renderer::lift(Gesture::Pointer pointer, bool cancelled) {
  gesture_.lift(pointer, cancelled, turntable_);
}

bool Renderer::frame(double now) {
  if (const auto status = program_.status(); status != graphics::Program::Status::ready) {
    return status == graphics::Program::Status::compiling;
  }

  const auto resting = placement_.above && scroll_ > resting_scroll;
  const auto drifting = !still_ && !resting;
  const auto interval = (now - std::exchange(last_frame_, now)) / 1000.0;
  if (drifting && resolution_.adapt(interval)) {
    fit_canvas();
  }
  if (!stale_ && !turntable_.turning() && now - last_step_ < drift_interval) {
    return true;
  }

  const auto step = std::clamp((now - std::exchange(last_step_, now)) / 1000.0, 0.0, maximum_step);
  // Coasting is motion the visitor did not directly make, so it waits on the
  // motion preference.
  const auto turned = turntable_.advance(static_cast<float>(step), !still_);
  if (drifting) {
    time_ += step;
  }
  if (drifting || turned || stale_) {
    draw();
    stale_ = false;
  }
  return drifting || turntable_.turning();
}

void Renderer::fit_canvas() {
  const auto extent = Extent::cover(viewport_, resolution_.scale());
  if (std::exchange(extent_, extent) != extent) {
    page_size_canvas(extent.width, extent.height);
    glViewport(0, 0, extent.width, extent.height);
  }
  stale_ = true;
}

void Renderer::draw() const {
  const std::array scene{Scene{
      .orientation = turntable_.orientation(),
      .resolution = {.x = static_cast<float>(extent_.width),
                     .y = static_cast<float>(extent_.height)},
      .center = {.x = placement_.center.x / viewport_.width,
                 .y = 1.0F - placement_.center.y / viewport_.height},
      .focal = placement_.focal(viewport_),
      .time = static_cast<float>(time_),
      .scroll = scroll_,
      .text_edge = viewport_.text_right / viewport_.width,
      .above = placement_.above ? 1.0F : 0.0F,
  }};
  uniforms_.write(std::as_bytes(std::span{scene}));
  // One triangle, which the vertex shader makes cover the canvas.
  glDrawArrays(GL_TRIANGLES, 0, 3);
}

} // namespace portfolio
