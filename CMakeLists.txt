cmake_minimum_required(VERSION 3.25)

project(
  portfolio
  VERSION 0.1.0
  LANGUAGES CXX
)

add_executable(portfolio src/main.cpp)

target_compile_features(portfolio PRIVATE cxx_std_23)
set_target_properties(portfolio PROPERTIES CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang|GNU)$")
  target_compile_options(portfolio PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

if(EMSCRIPTEN)
  target_sources(portfolio PRIVATE src/renderer.cpp)

  set(SITE_URL "https://phong.computer/")
  set(COPYRIGHT_YEAR "2026")
  set(SITE_DIR "${CMAKE_BINARY_DIR}/site")

  execute_process(
    COMMAND git rev-parse --short=12 HEAD
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    OUTPUT_VARIABLE ASSET_VERSION
    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET
  )
  if(NOT ASSET_VERSION)
    set(ASSET_VERSION dev)
  endif()
  execute_process(
    COMMAND git log -1 --format=%cI
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    OUTPUT_VARIABLE SITE_UPDATED
    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET
  )
  if(NOT SITE_UPDATED)
    string(TIMESTAMP SITE_UPDATED "%Y-%m-%dT%H:%M:%SZ" UTC)
  endif()

  set(BUNDLE_NAME "portfolio.${ASSET_VERSION}")
  set(STYLE_NAME "styles.${ASSET_VERSION}.css")
  set(FAVICON_SVG_NAME "favicon.${ASSET_VERSION}.svg")
  set(FAVICON_PNG_NAME "favicon.${ASSET_VERSION}.png")

  set_target_properties(
    portfolio
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${SITE_DIR}"
               OUTPUT_NAME "${BUNDLE_NAME}"
               SUFFIX ".js"
  )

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

  file(GLOB STALE_ASSETS "${SITE_DIR}/portfolio*" "${SITE_DIR}/styles*" "${SITE_DIR}/favicon*")
  list(
    REMOVE_ITEM
    STALE_ASSETS
    "${SITE_DIR}/${BUNDLE_NAME}.js"
    "${SITE_DIR}/${BUNDLE_NAME}.wasm"
    "${SITE_DIR}/${STYLE_NAME}"
    "${SITE_DIR}/${FAVICON_SVG_NAME}"
    "${SITE_DIR}/${FAVICON_PNG_NAME}"
  )
  if(STALE_ASSETS)
    file(REMOVE ${STALE_ASSETS})
  endif()

  # Indentation, and line breaks between tags, carry no meaning in the page or its styles, so they
  # are not shipped.
  configure_file("${PROJECT_SOURCE_DIR}/web/index.html" "${CMAKE_BINARY_DIR}/index.html" @ONLY)
  configure_file("${PROJECT_SOURCE_DIR}/web/styles.css" "${CMAKE_BINARY_DIR}/styles.css" COPYONLY)
  foreach(page_file IN ITEMS "index.html" "styles.css")
    file(READ "${CMAKE_BINARY_DIR}/${page_file}" PAGE)
    string(REGEX REPLACE "\n[ ]+" "\n" PAGE "${PAGE}")
    string(REGEX REPLACE "\n\n+" "\n" PAGE "${PAGE}")
    string(REGEX REPLACE ">\n<" "><" PAGE "${PAGE}")
    if(page_file STREQUAL "styles.css")
      file(WRITE "${SITE_DIR}/${STYLE_NAME}" "${PAGE}")
    else()
      file(WRITE "${SITE_DIR}/${page_file}" "${PAGE}")
    endif()
  endforeach()
  file(GLOB FONT_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/web/fonts/*.woff2"
       "${PROJECT_SOURCE_DIR}/web/fonts/*.txt"
  )
  file(REMOVE_RECURSE "${SITE_DIR}/fonts")
  file(COPY ${FONT_FILES} DESTINATION "${SITE_DIR}/fonts")
  configure_file("${PROJECT_SOURCE_DIR}/web/favicon.svg" "${SITE_DIR}/${FAVICON_SVG_NAME}" COPYONLY)
  configure_file("${PROJECT_SOURCE_DIR}/web/favicon.png" "${SITE_DIR}/${FAVICON_PNG_NAME}" COPYONLY)
  configure_file("${PROJECT_SOURCE_DIR}/web/_headers" "${SITE_DIR}/_headers" @ONLY)
  configure_file("${PROJECT_SOURCE_DIR}/web/404.html" "${SITE_DIR}/404.html" @ONLY)
  configure_file(
    "${PROJECT_SOURCE_DIR}/web/apple-touch-icon.png" "${SITE_DIR}/apple-touch-icon.png" COPYONLY
  )
  # For search engines, AI crawlers, and link previews.
  configure_file("${PROJECT_SOURCE_DIR}/web/robots.txt" "${SITE_DIR}/robots.txt" @ONLY)
  configure_file("${PROJECT_SOURCE_DIR}/web/sitemap.xml" "${SITE_DIR}/sitemap.xml" @ONLY)
  configure_file("${PROJECT_SOURCE_DIR}/web/llms.txt" "${SITE_DIR}/llms.txt" COPYONLY)
  configure_file("${PROJECT_SOURCE_DIR}/web/og.jpg" "${SITE_DIR}/og.jpg" COPYONLY)
  # The IndexNow key, proof to search engines that update notices come from this site. The deploy
  # workflow sends the same key.
  set(INDEXNOW_KEY "e7c1deba55693f3543af19e2815bbff3")
  configure_file(
    "${PROJECT_SOURCE_DIR}/web/${INDEXNOW_KEY}.txt" "${SITE_DIR}/${INDEXNOW_KEY}.txt" COPYONLY
  )
endif()
