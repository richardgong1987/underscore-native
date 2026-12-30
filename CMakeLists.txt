cmake_minimum_required(VERSION 3.25)
project(underscore_native LANGUAGES CXX)

option(ADDON_SANITIZE "Build with AddressSanitizer and UBSan" OFF)

set(NODE_MODULES "${CMAKE_SOURCE_DIR}/node_modules")
if(NOT EXISTS "${NODE_MODULES}/node-addon-api/napi.h")
  message(FATAL_ERROR "Node-API headers not found. Run `npm install` first.")
endif()

add_library(addon MODULE
  src/addon.cpp
  src/each.cpp)
# Lets the debugger print JS values.
target_sources(addon PRIVATE $<$<CONFIG:Debug>:src/debug_show.cpp>)

target_compile_features(addon PRIVATE cxx_std_20)
target_compile_options(addon PRIVATE -Wall -Wextra)
target_compile_definitions(addon PRIVATE NAPI_VERSION=9 NAPI_CPP_EXCEPTIONS)
# SYSTEM keeps our warning flags from firing inside third-party headers.
target_include_directories(addon SYSTEM PRIVATE
  "${NODE_MODULES}/node-api-headers/include"
  "${NODE_MODULES}/node-addon-api")

set_target_properties(addon PROPERTIES
  CXX_EXTENSIONS OFF
  CXX_VISIBILITY_PRESET hidden
  PREFIX ""
  SUFFIX ".node")

if(APPLE)
  # The napi_* symbols live in the node executable and are resolved at load time.
  target_link_options(addon PRIVATE -undefined dynamic_lookup)
endif()

if(ADDON_SANITIZE)
  set(SANITIZER_FLAGS -fsanitize=address,undefined -fno-sanitize-recover=all)
  target_compile_options(addon PRIVATE ${SANITIZER_FLAGS} -fno-omit-frame-pointer)
  target_link_options(addon PRIVATE ${SANITIZER_FLAGS})
endif()
