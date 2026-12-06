#ifndef FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_LINUX_BRIGHTNESS_BACKEND_H_
#define FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_LINUX_BRIGHTNESS_BACKEND_H_

#include <glib.h>

namespace screen_brightness_linux {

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
// brightness (a writable sysfs device, a usable X11 XRandR backlight, or a
// reachable logind session). Used to answer `canChangeSystemBrightness`.
bool CanChangeBrightness();

}  // namespace screen_brightness_linux

#endif  // FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_LINUX_BRIGHTNESS_BACKEND_H_
