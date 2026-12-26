## Unreleased

### Feature

* add layered brightness backends: `/sys/class/backlight` (sysfs), X11 XRandR `Backlight`, and `org.freedesktop.login1` D-Bus `SetBrightness`
* add `isAutoBrightness`, `setAutoBrightness`, and `onAutoBrightnessChanged` (backed by GNOME `org.gnome.settings-daemon.plugins.power ambient-enabled`; reported as unsupported on other desktops)
* emit `onSystemScreenBrightnessChanged` and `onApplicationScreenBrightnessChanged` on external brightness changes while listened to
* report actual backend availability in `canChangeSystemBrightness` (memoized for 2 seconds and synced with write outcomes)

### Fix

* apply default `isAutoReset`, `isAnimate`, and `-1` brightness sentinels in `screen_brightness_linux_plugin_init()`
* guard lifecycle pause/resume transitions with `is_paused`, capture the system baseline before the first override, read live brightness from `system` when no override is active, deduplicate resume emissions, and restore active overrides on window destroy/plugin dispose
* break the GObject channel reference cycle using weak event-channel pointers so `dispose` runs cleanly on teardown
* validate method arguments and reject missing/invalid/NaN values with `-2`, and return `-1` when no backend can apply a write
* clamp brightness percentages into `0.0` - `1.0` and floor raw writes at `1` so panels are not turned off
* capture X11 errors via a scoped handler instead of aborting, validate ranged 32-bit XRandR properties, and declare X11/XRandR/GIO in `CMakeLists.txt`
* cache discovered sysfs devices, cache negative `CanChangeBrightness` write outcomes for the TTL, manage `FlValue` and `FlMethodResponse` ownership with `g_autoptr`, and disconnect toplevel window signals safely

### Tests

* add C++ unit tests in `test/cpp/brightness_backend_test.cc` runnable via `tools/run_backend_tests.sh` or `-DSCREEN_BRIGHTNESS_LINUX_BUILD_TESTS=ON`

## 0.1.0-dev.1

* initial release
