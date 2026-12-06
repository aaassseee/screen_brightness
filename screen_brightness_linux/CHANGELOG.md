## Unreleased

### Feature

* add a layered brightness backend for Linux: `/sys/class/backlight` (sysfs) first, then the X11 XRandR `Backlight` property, then the `org.freedesktop.login1` D-Bus `SetBrightness` method as a last resort
* add `isAutoBrightness`, `setAutoBrightness` and the `auto_brightness_changed` event channel
  * GNOME reads/writes/watches `org.gnome.settings-daemon.plugins.power ambient-enabled`
  * other desktops report the setting as unsupported (`isAutoBrightness` returns `null`, `setAutoBrightness` throws `-1 "Unable to change auto brightness mode"`)
  * `setAutoBrightness` reports `-2` when the `isAutoBrightness` argument is missing
* optionally probe `net.hadess.SensorProxy` for an ambient light sensor (diagnostic only)
* emit `onSystemScreenBrightnessChanged` / `onApplicationScreenBrightnessChanged` when the brightness is changed outside the plugin (brightness keys, desktop settings, other applications) while those streams are listened to
* `canChangeSystemBrightness` now reports whether a writable brightness backend is actually available instead of always returning `true`

### Fix

* `set_brightness` used `XRRScreenResources` after it had been freed and wrote a `double` into a 32-bit `XA_INTEGER` property
* reject missing or wrongly typed `brightness`, `isAutoReset`, `isAnimate` and `isAutoBrightness` arguments with `-2` instead of dereferencing `NULL`
* declare the X11/XRandR and GIO pkg-config dependencies in `linux/CMakeLists.txt`

## 0.1.0-dev.1

* initial release
