#!/usr/bin/env bash
#
# Builds and runs the unit tests of the Linux brightness backend.
#
# The tests cover the device independent helpers (backlight device scoring and the
# brightness value mapping), so they need glib/gio and x11/xrandr, but neither
# Flutter nor a running desktop session.
#
# Usage:
#   bash tools/run_backend_tests.sh     # works without a checked in exec bit
#   tools/run_backend_tests.sh          # when the file is executable
#
# Run it from anywhere: the paths are resolved relative to this file. Invoking it
# through a symlink is not supported (dirname would resolve the link, not the
# script).
set -eu

script_dir="$(cd "$(dirname "$0")" && pwd)"
package_dir="$(dirname "$script_dir")"
build_dir="${TMPDIR:-/tmp}/screen_brightness_linux_tests"

# $CXX may contain flags (for example "ccache g++"), so it is expanded as a
# command and the first word is the one that gets validated.
# shellcheck disable=SC2086
set -- ${CXX:-g++}
compiler="$1"

if ! command -v pkg-config >/dev/null 2>&1; then
  echo "pkg-config is required (install pkg-config, libglib2.0-dev, libx11-dev and libxrandr-dev)" >&2
  exit 1
fi

if ! command -v "$compiler" >/dev/null 2>&1; then
  echo "$compiler is required (install g++, or set CXX to another C++ compiler)" >&2
  exit 1
fi

mkdir -p "$build_dir"

# Word splitting of the pkg-config output is intentional.
# shellcheck disable=SC2046
"$@" -std=c++14 -Wall -Wextra -Werror \
  -I "$package_dir/linux" \
  "$package_dir/test/cpp/brightness_backend_test.cc" \
  "$package_dir/linux/brightness_backend.cc" \
  $(pkg-config --cflags --libs gio-2.0 glib-2.0 x11 xrandr) \
  -o "$build_dir/brightness_backend_test"

"$build_dir/brightness_backend_test"
