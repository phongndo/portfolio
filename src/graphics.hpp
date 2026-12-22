#ifndef PORTFOLIO_GRAPHICS_HPP
#define PORTFOLIO_GRAPHICS_HPP

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>

#include <GLES3/gl3.h>
#include <emscripten/html5_webgl.h>

// The few WebGL objects that one fullscreen shader needs.
namespace portfolio::graphics {

// Failures are fixed messages, reported once at the top.
template <typename T> using Result = std::expected<T, const char *>;

// Owns a handle and gives it to Release at the end. Zero means none.
template <typename Handle, auto Release> class Unique final {
public:
  constexpr explicit Unique(Handle handle) : handle_{handle} {}
  constexpr Unique(Unique &&other) noexcept : handle_{std::exchange(other.handle_, Handle{})} {}
  constexpr Unique &operator=(Unique &&other) noexcept {
    std::swap(handle_, other.handle_);
    return *this;
  }
  constexpr ~Unique() {
    if (handle_ != Handle{}) {
      Release(handle_);
    }
  }

  [[nodiscard]] constexpr Handle get() const { return handle_; }

private:
  Handle handle_;
};

using Context = Unique<EMSCRIPTEN_WEBGL_CONTEXT_HANDLE, emscripten_webgl_destroy_context>;

// Creates a WebGL2 context on the canvas that the selector finds and makes it
// the current one, which everything below draws with.
[[nodiscard]] Result<Context> create_context(const char *canvas);

// A shader program. Browsers that can compile in the background do.
class Program final {
public:
  enum class Status : std::uint8_t { compiling, ready, failed };

  [[nodiscard]] static Program compile(const char *vertex, const char *fragment);

  // Checks on the compilation. Once ready, the program is in use.
  [[nodiscard]] Status status();

private:
  Program(GLuint program, bool in_background) : program_{program}, in_background_{in_background} {}

  Unique<GLuint, [](GLuint program) { glDeleteProgram(program); }> program_;
  bool in_background_;
  Status status_{Status::compiling};
};

// The buffer behind the program's first uniform block.
class UniformBuffer final {
public:
  [[nodiscard]] static UniformBuffer create();

  void write(std::span<const std::byte> bytes) const;

private:
  explicit UniformBuffer(GLuint buffer) : buffer_{buffer} {}

  Unique<GLuint, [](GLuint buffer) { glDeleteBuffers(1, &buffer); }> buffer_;
};

} // namespace portfolio::graphics

#endif
