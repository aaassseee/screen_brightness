#ifndef FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_LINUX_BRIGHTNESS_BACKEND_H_
#define FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_LINUX_BRIGHTNESS_BACKEND_H_

#include <glib.h>

namespace screen_brightness_linux {

// Lowest raw value written to a sysfs backlight device. Writing 0 turns many
// panels fully off, which leaves the user with a black screen and no way to
// raise the brightness again, so the value is floored like the desktop
// brightness daemons do.
constexpr long kMinimumBacklightValue = 1;

// Scores a sysfs "type" value so firmware/platform backlights are preferred
// over raw ones when several devices exist. Higher is better.
int BacklightTypeScore(const gchar* type);

// Maps a raw device brightness into 0.0 - 1.0, clamped into the supported
// range. A stale XRandR range or a driver that reports a value outside
// |minimum| - |maximum| would otherwise reach Dart as an out of range value and
// make the `application`/`system` getters throw RangeError.
double BrightnessPercentage(double minimum, double maximum, double current);

// Maps a normalised brightness (0.0 - 1.0) into raw device units, clamped into
// |minimum| - |maximum|. Returns |minimum| when the range is not usable.
long BrightnessValue(double percentage, double minimum, double maximum);

// Reads the current backlight brightness in raw device units.
//
// The backend tries sysfs (/sys/class/backlight) first and falls back to the
// X11 XRandR "Backlight" output property. On success it returns true and fills
// |minimum|, |maximum| and |current| with the raw device range/value, and
// |device_name| with the sysfs device name (or NULL when X11 was used; free
// with g_free()).
bool ReadBrightness(double& minimum, double& maximum, double& current,
                    gchar** device_name);

// Writes a normalised brightness (0.0 - 1.0) to the backlight.
//
// The backend tries sysfs first, then X11 XRandR, then the logind D-Bus
// SetBrightness method. Returns true when any backend applied the value.
bool WriteBrightness(double percentage);

// Returns true when at least one backend is currently able to change the
// brightness: a writable sysfs device, a usable X11 XRandR backlight, or a
// sysfs device plus a reachable logind session. A reachable system bus alone is
// not enough because SetBrightness needs a backlight device to talk about.
// Used to answer `canChangeSystemBrightness`.
bool CanChangeBrightness();

}  // namespace screen_brightness_linux

#endif  // FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_LINUX_BRIGHTNESS_BACKEND_H_
