# The Flutter tooling requires that developers have CMake 3.10 or later
# installed. You should not increase this version, as doing so will cause
# the plugin to fail to compile for some customers of the plugin.
cmake_minimum_required(VERSION 3.10)

# Project-level configuration.
set(PROJECT_NAME "screen_brightness_linux")
project(${PROJECT_NAME} LANGUAGES CXX)

# This value is used when generating builds using this plugin, so it must
# not be changed.
set(PLUGIN_NAME "screen_brightness_linux_plugin")

# Define the plugin library target. Its name must not be changed (see comment
# on PLUGIN_NAME above).
#
# Any new source files that you add to the plugin should be added here.
add_library(${PLUGIN_NAME} SHARED
  "screen_brightness_linux_plugin.cc"
  "brightness_backend.cc"
  "auto_brightness.cc"
)

# Apply a standard set of build settings that are configured in the
# application-level CMakeLists.txt. This can be removed for plugins that want
# full control over build settings.
apply_standard_settings(${PLUGIN_NAME})

# Symbols are hidden by default to reduce the chance of accidental conflicts
# between plugins. This should not be removed; any symbols that should be
# exported should be explicitly exported with the FLUTTER_PLUGIN_EXPORT macro.
set_target_properties(${PLUGIN_NAME} PROPERTIES
  CXX_VISIBILITY_PRESET hidden)
target_compile_definitions(${PLUGIN_NAME} PRIVATE FLUTTER_PLUGIN_IMPL)

# Source include directories and library dependencies. Add any plugin-specific
# dependencies here.
target_include_directories(${PLUGIN_NAME} INTERFACE
  "${CMAKE_CURRENT_SOURCE_DIR}/include")

# System dependencies used by the brightness backend and the auto brightness
# provider: sysfs, X11 XRandR, GIO/GSettings and the logind D-Bus API.
find_package(PkgConfig REQUIRED)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0 glib-2.0)
pkg_check_modules(X11 REQUIRED IMPORTED_TARGET x11 xrandr)

target_link_libraries(${PLUGIN_NAME} PRIVATE flutter)
target_link_libraries(${PLUGIN_NAME} PRIVATE PkgConfig::GTK)
target_link_libraries(${PLUGIN_NAME} PRIVATE PkgConfig::GIO)
target_link_libraries(${PLUGIN_NAME} PRIVATE PkgConfig::X11)

# List of absolute paths to libraries that should be bundled with the plugin.
# This list could contain prebuilt libraries, or libraries created by an
# external build triggered from this build file.
set(screen_brightness_linux_bundled_libraries
  ""
  PARENT_SCOPE
)

# === Tests ===
# The brightness value mapping and the backlight device scoring are unit tested
# without the Flutter engine, so the test binary only needs gio and x11/xrandr.
# The tests are opt in, for example from the example app directory:
#
#   flutter build linux --debug                 # generates the CMake build
#   cmake -DSCREEN_BRIGHTNESS_LINUX_BUILD_TESTS=ON build/linux/x64/debug
#   cmake --build build/linux/x64/debug --target screen_brightness_linux_test
#   (cd build/linux/x64/debug/plugins/screen_brightness_linux && ctest --output-on-failure)
#
# `ctest --test-dir` is avoided on purpose: it needs CMake 3.20 while this file
# still supports 3.10.
#
# `bash tools/run_backend_tests.sh` builds and runs the same tests without CMake,
# which is what the CI job uses. The release configuration is not built here
# because the plugin target already compiles these sources with -O3 -DNDEBUG in a
# release build of the example.
option(SCREEN_BRIGHTNESS_LINUX_BUILD_TESTS
       "Build the screen_brightness_linux unit tests" OFF)

if(SCREEN_BRIGHTNESS_LINUX_BUILD_TESTS)
  enable_testing()

  set(TEST_RUNNER "${PROJECT_NAME}_test")
  add_executable(${TEST_RUNNER}
    "${CMAKE_CURRENT_SOURCE_DIR}/brightness_backend.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../test/cpp/brightness_backend_test.cc"
  )

  apply_standard_settings(${TEST_RUNNER})
  target_include_directories(${TEST_RUNNER} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(${TEST_RUNNER} PRIVATE PkgConfig::GIO)
  target_link_libraries(${TEST_RUNNER} PRIVATE PkgConfig::X11)

  add_test(NAME ${TEST_RUNNER} COMMAND ${TEST_RUNNER})
endif()
