cmake_minimum_required(VERSION 3.30)

project(
  portfolio
  VERSION 0.1.0
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# The project has no modules, and nixpkgs' Emscripten has no scanner for them.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)

if(NOT EMSCRIPTEN)
  # Puts the pages and the bundle together into the site.
  add_executable(build_site tools/build_site.cpp)

  # What the site decides without a browser is plain C++, so it is tested here.
  enable_testing()
  add_executable(portfolio_tests tests/tests.cpp)
  target_include_directories(portfolio_tests PRIVATE src tools)
  add_test(NAME portfolio_tests COMMAND portfolio_tests)
  return()
endif()

# The page's script and WebAssembly module. tools/build_site.cpp puts them on the page.
add_executable(portfolio src/main.cpp src/graphics.cpp src/renderer.cpp)
# C++26 has #embed, but Clang 22 still calls it an extension from C23.
target_compile_options(portfolio PRIVATE -Oz -flto -fno-exceptions -fno-rtti -Wno-c23-extensions)
target_link_options(
  portfolio
  PRIVATE
  -Oz
  -flto
  "SHELL:--closure 1"
  "SHELL:--js-library ${PROJECT_SOURCE_DIR}/src/page.js"
  -lwebgl.js
  -sENVIRONMENT=web
  # The runtime takes options from a global of this name. It needs none, and this one is always
  # there.
  -sEXPORT_NAME=self
  -sMINIMAL_RUNTIME
  -sMINIMAL_RUNTIME_STREAMING_WASM_INSTANTIATION
  -sDYNAMIC_EXECUTION=0
  # glGetProgramInfoLog needs this but forgets to ask for it.
  "-sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=$stringToUTF8"
  -sMIN_WEBGL_VERSION=2
  -sMAX_WEBGL_VERSION=2
  -sGL_TRACK_ERRORS=0
  -sGL_ENABLE_GET_PROC_ADDRESS=0
  -sGL_SUPPORT_AUTOMATIC_ENABLE_EXTENSIONS=0
  -sGL_SUPPORT_SIMPLE_ENABLE_EXTENSIONS=0
  -sGL_WORKAROUND_SAFARI_GETCONTEXT_BUG=0
  # Nothing allocates, so one 64 KiB page holds the data and the stack.
  -sMALLOC=none
  -sINITIAL_MEMORY=65536
  -sSTACK_SIZE=16384
)
set_target_properties(
  portfolio PROPERTIES SUFFIX ".js" LINK_DEPENDS "${PROJECT_SOURCE_DIR}/src/page.js"
)
