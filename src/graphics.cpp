#include "graphics.hpp"

#include <array>

#include <emscripten/console.h>

namespace portfolio::graphics {

namespace {

// From KHR_parallel_shader_compile, which WebGL offers but GLES3 does not declare.
constexpr GLenum completion_status = 0x91B1;

[[nodiscard]] GLuint compile(GLenum stage, const char *source) {
  const auto shader = glCreateShader(stage);
  glShaderSource(shader, 1, &source, nullptr);
  glCompileShader(shader);
  return shader;
}

[[nodiscard]] bool query(GLuint program, GLenum parameter) {
  GLint value{};
  glGetProgramiv(program, parameter, &value);
  return value != GL_FALSE;
}

} // namespace

Result<Context> create_context(const char *canvas) {
  EmscriptenWebGLContextAttributes attributes;
  emscripten_webgl_init_context_attributes(&attributes);
  attributes.alpha = false;
  attributes.depth = false;
  attributes.antialias = false;
  attributes.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
  attributes.majorVersion = 2;
  attributes.enableExtensionsByDefault = false;
  attributes.desynchronized = true;

  Context context{emscripten_webgl_create_context(canvas, &attributes)};
  if (context.get() == 0) {
    return std::unexpected{"Unable to create a WebGL2 context"};
  }
  if (emscripten_webgl_make_context_current(context.get()) != EMSCRIPTEN_RESULT_SUCCESS) {
    return std::unexpected{"Unable to activate the WebGL2 context"};
  }
  return context;
}

Program Program::compile(const char *vertex, const char *fragment) {
  const auto in_background = emscripten_webgl_enable_extension(
      emscripten_webgl_get_current_context(), "KHR_parallel_shader_compile");
  const auto program = glCreateProgram();
  for (const auto shader : {graphics::compile(GL_VERTEX_SHADER, vertex),
                            graphics::compile(GL_FRAGMENT_SHADER, fragment)}) {
    glAttachShader(program, shader);
    // The program keeps the shader for as long as it needs it.
    glDeleteShader(shader);
  }
  glLinkProgram(program);
  return Program{program, in_background};
}

Program::Status Program::status() {
  const auto program = program_.get();
  if (status_ != Status::compiling || (in_background_ && !query(program, completion_status))) {
    return status_;
  }
  if (query(program, GL_LINK_STATUS)) {
    glUseProgram(program);
    return status_ = Status::ready;
  }
  std::array<char, 1024> log{};
  glGetProgramInfoLog(program, log.size(), nullptr, log.data());
  emscripten_console_error(log.data());
  return status_ = Status::failed;
}

UniformBuffer UniformBuffer::create() {
  GLuint buffer{};
  glGenBuffers(1, &buffer);
  glBindBufferBase(GL_UNIFORM_BUFFER, 0, buffer);
  return UniformBuffer{buffer};
}

void UniformBuffer::write(std::span<const std::byte> bytes) const {
  glBufferData(GL_UNIFORM_BUFFER, static_cast<GLsizeiptr>(bytes.size()), bytes.data(),
               GL_DYNAMIC_DRAW);
}

} // namespace portfolio::graphics
