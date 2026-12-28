# The Stage 0 probe: a development mod, never released.
#
#   python3 tools/fetch_sdk.py          # the SDK sdk.lock pins, into .sdk/
#   cmake -S . -B build -G Ninja && cmake --build build
#   python3 .sdk/openrac-mod-sdk-*/tools/package_mod.py build/package/rac3_weapons_probe -o dist
cmake_minimum_required(VERSION 3.20)
project(rac3_weapons_probe LANGUAGES C CXX)

if(MSVC)
  add_compile_options(/utf-8)
endif()

if(NOT OpenRACMod_DIR)
  if(DEFINED OPENRAC_SDK)
    set(OpenRACMod_DIR "${OPENRAC_SDK}/cmake")
  else()
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/sdk.lock" lock)
    string(JSON sdk_version GET "${lock}" version)
    set(OpenRACMod_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.sdk/openrac-mod-sdk-${sdk_version}/cmake")
    if(NOT EXISTS "${OpenRACMod_DIR}/OpenRACModConfig.cmake")
      message(FATAL_ERROR "No OpenRAC mod SDK ${sdk_version}: run python3 tools/fetch_sdk.py first")
    endif()
  endif()
endif()
find_package(OpenRACMod 1.42 REQUIRED)

openrac_add_mod(rac3_weapons_probe MANIFEST openrac-mod.json SOURCES src/probe.cpp)
if(NOT MSVC)
  target_compile_options(rac3_weapons_probe PRIVATE -Wall -Wextra)
endif()
if(MINGW)
  target_link_options(rac3_weapons_probe PRIVATE -static)
endif()
add_custom_command(TARGET rac3_weapons_probe POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/assets
          ${CMAKE_BINARY_DIR}/package/rac3_weapons_probe/assets)
