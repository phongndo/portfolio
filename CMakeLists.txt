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
add_executable(portfolio src/main.cpp src/renderer.cpp)
target_compile_options(portfolio PRIVATE -Oz -flto)
target_link_options(
  portfolio
  PRIVATE
  -Oz
  -flto
  "SHELL:--closure 1"
  "SHELL:-sINCOMING_MODULE_JS_API=[]"
  "SHELL:-sENVIRONMENT=web"
  "SHELL:-sFILESYSTEM=0"
  "SHELL:-sMALLOC=emmalloc"
  "SHELL:-sEXIT_RUNTIME=0"
  "SHELL:-sINITIAL_HEAP=1048576"
  "SHELL:-sALLOW_MEMORY_GROWTH=0"
  "SHELL:-sMIN_WEBGL_VERSION=2"
  "SHELL:-sMAX_WEBGL_VERSION=2"
)
set_target_properties(portfolio PROPERTIES SUFFIX ".js")
