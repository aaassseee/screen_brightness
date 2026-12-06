// Unit tests for the device independent helpers of the Linux brightness
// backend.
//
// The sysfs/X11/logind backends themselves talk to the running machine, so only
// the value mapping and the device scoring are covered here. Those are the parts
// that decide which backlight device is used, what raw value is written to it
// and what value Dart receives.
//
// Built and executed by .github/workflows/screen_brightness.yml:
//
//   g++ -std=c++14 -Wall -Werror \
//       -I screen_brightness_linux/linux \
//       screen_brightness_linux/test/cpp/brightness_backend_test.cc \
//       screen_brightness_linux/linux/brightness_backend.cc \
//       $(pkg-config --cflags --libs gio-2.0 glib-2.0 x11 xrandr) \
//       -o brightness_backend_test

#include <cmath>
#include <cstdio>

#include "brightness_backend.h"

namespace {

int g_failures = 0;

void ExpectTrue(bool condition, const char* expression, const char* file, int line) {
  if (!condition) {
    std::fprintf(stderr, "%s:%d: expected %s\n", file, line, expression);
    ++g_failures;
  }
}

void ExpectLong(long actual, long expected, const char* expression, const char* file, int line) {
  if (actual != expected) {
    std::fprintf(stderr, "%s:%d: expected %s == %ld, got %ld\n", file, line, expression, expected,
                 actual);
    ++g_failures;
  }
}

void ExpectDouble(double actual, double expected, const char* expression, const char* file,
                  int line) {
  if (std::fabs(actual - expected) > 1e-9) {
    std::fprintf(stderr, "%s:%d: expected %s == %f, got %f\n", file, line, expression, expected,
                 actual);
    ++g_failures;
  }
}

}  // namespace

#define EXPECT_TRUE(expression) ExpectTrue((expression), #expression, __FILE__, __LINE__)
#define EXPECT_LONG(actual, expected) ExpectLong((actual), (expected), #actual, __FILE__, __LINE__)
#define EXPECT_DOUBLE(actual, expected) \
  ExpectDouble((actual), (expected), #actual, __FILE__, __LINE__)

int main() {
  using screen_brightness_linux::BacklightTypeScore;
  using screen_brightness_linux::BrightnessPercentage;
  using screen_brightness_linux::BrightnessValue;
  using screen_brightness_linux::kMinimumBacklightValue;

  // Device preference: firmware > platform > raw > unknown.
  EXPECT_LONG(BacklightTypeScore(nullptr), 0);
  EXPECT_LONG(BacklightTypeScore("firmware"), 3);
  EXPECT_LONG(BacklightTypeScore("platform"), 2);
  EXPECT_LONG(BacklightTypeScore("raw"), 1);
  EXPECT_LONG(BacklightTypeScore(""), 0);
  EXPECT_LONG(BacklightTypeScore("something-else"), 0);
  EXPECT_TRUE(BacklightTypeScore("firmware") > BacklightTypeScore("platform"));
  EXPECT_TRUE(BacklightTypeScore("platform") > BacklightTypeScore("raw"));

  // Raw device value -> 0.0 - 1.0.
  EXPECT_DOUBLE(BrightnessPercentage(0, 100, 0), 0.0);
  EXPECT_DOUBLE(BrightnessPercentage(0, 100, 50), 0.5);
  EXPECT_DOUBLE(BrightnessPercentage(0, 100, 100), 1.0);
  EXPECT_DOUBLE(BrightnessPercentage(10, 110, 60), 0.5);

  // Out of range values are clamped instead of reaching Dart as a RangeError.
  EXPECT_DOUBLE(BrightnessPercentage(0, 100, 200), 1.0);
  EXPECT_DOUBLE(BrightnessPercentage(0, 100, -20), 0.0);
  EXPECT_DOUBLE(BrightnessPercentage(0, 100, NAN), 0.0);

  // A stale or empty XRandR range must not divide by zero.
  EXPECT_DOUBLE(BrightnessPercentage(100, 100, 100), 0.0);
  EXPECT_DOUBLE(BrightnessPercentage(0, 0, 0), 0.0);

  // 0.0 - 1.0 -> raw device value.
  EXPECT_LONG(BrightnessValue(0.0, 0, 100), 0);
  EXPECT_LONG(BrightnessValue(0.5, 0, 100), 50);
  EXPECT_LONG(BrightnessValue(1.0, 0, 100), 100);
  EXPECT_LONG(BrightnessValue(0.5, 10, 110), 60);
  EXPECT_LONG(BrightnessValue(-1.0, 0, 100), 0);
  EXPECT_LONG(BrightnessValue(2.0, 0, 100), 100);
  EXPECT_LONG(BrightnessValue(NAN, 0, 100), 0);
  EXPECT_LONG(BrightnessValue(0.5, 0, 0), 0);

  // Round trip: the value the plugin caches is what it wrote to the device.
  EXPECT_DOUBLE(BrightnessPercentage(0, 100, BrightnessValue(0.37, 0, 100)), 0.37);

  // The floor that keeps a sysfs write from turning the panel off.
  EXPECT_LONG(kMinimumBacklightValue, 1);

  if (g_failures != 0) {
    std::fprintf(stderr, "%d assertion(s) failed\n", g_failures);
    return 1;
  }

  std::printf("brightness backend tests passed\n");
  return 0;
}
