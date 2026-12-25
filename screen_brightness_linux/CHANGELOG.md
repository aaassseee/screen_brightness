## Unreleased

### Feature

* add a layered brightness backend for Linux: `/sys/class/backlight` (sysfs) first, then the X11 XRandR `Backlight` property, then the `org.freedesktop.login1` D-Bus `SetBrightness` method as a last resort
* add `isAutoBrightness`, `setAutoBrightness` and the `auto_brightness_changed` event channel
  * GNOME reads/writes/watches `org.gnome.settings-daemon.plugins.power ambient-enabled`
  * other desktops report the setting as unsupported (`isAutoBrightness` returns `null`, `setAutoBrightness` throws `-1 "Unable to change auto brightness mode"`)
  * `setAutoBrightness` reports `-2` when the `isAutoBrightness` argument is missing
* emit `onSystemScreenBrightnessChanged` / `onApplicationScreenBrightnessChanged` when the brightness is changed outside the plugin (brightness keys, desktop settings, other applications) while those streams are listened to
* `canChangeSystemBrightness` now reports whether a writable brightness backend is actually available instead of always returning `true`

### Fix

* `set_brightness` used `XRRScreenResources` after it had been freed and wrote a `double` into a 32-bit `XA_INTEGER` property
* reject missing or wrongly typed `brightness`, `isAutoReset`, `isAnimate` and `isAutoBrightness` arguments with `-2` instead of dereferencing `NULL`
* declare the X11/XRandR and GIO pkg-config dependencies in `linux/CMakeLists.txt`
* `isAutoReset`, `isAnimate` and the `-1` brightness sentinels were only declared as default member initializers, which `g_object_new()` never runs (it zeroes the instance), so the lifecycle reset was disabled and `isAutoReset` reported `false` by default; the defaults are applied in `screen_brightness_linux_plugin_init()` now
* `setSystemScreenBrightness`, `setApplicationScreenBrightness` and `resetApplicationScreenBrightness` reported success even when no backend could apply the value (the `try`/`catch` around `WriteBrightness()` could never run because it reports failures through its return value); they answer `-1` and keep the cached value unchanged now
* events are only sent while the stream is listened to, and a failed `fl_event_channel_send()` is logged with `g_warning`
* a rejected XRandR request reached Xlib's default error handler, which terminates the process; the error is captured and reported as a failed write so the logind fallback still runs
* the X11 `Backlight` range is only used when the property is actually a ranged property and the value has a 32 bit format
* brightness percentages are clamped into `0.0` - `1.0`, a stale device range can no longer make the Dart `system`/`application` getters throw `RangeError`
* writing `0` to a sysfs backlight no longer turns the panel fully off, the raw value is floored at `1`
* `canChangeSystemBrightness` only checked whether the system bus was reachable and reported `true` on machines without any backlight device; a sysfs device is required for the logind fallback now
* cache the discovered sysfs device so the 1 Hz brightness poll does not rescan `/sys/class/backlight` on every tick
* connect the toplevel window signals with `g_signal_connect_object()` and a weak pointer, so a window destroyed before the plugin cannot leave dangling handlers behind
* drop the `net.hadess.SensorProxy` probe, it only emitted a debug message but spent a blocking system bus round trip during plugin registration
* the `FlValue` handed to `fl_method_call_respond_success()` and `fl_event_channel_send()` is borrowed by those functions, but it was created inline and never unreferenced, so every reply and every emitted event leaked one `FlValue`; the values are held by `g_autoptr` now
* `canChangeSystemBrightness` can open an X display and query the system bus, so the answer is memoized for two seconds and kept in sync with the brightness writes: a successful write locks the answer to `true`, a failed write drops a stale `true` (a failed write on a machine without a usable backend does not force a re-probe)
* the sysfs device discovery no longer reads the current brightness (only `ReadSysfsCurrent()` does), and the `0.0` - `1.0` clamp has a single source of truth in `BrightnessValue()`
* document why a failed brightness *write* does not invalidate the discovered-device cache while a failed *read* does

### Tests

* add `test/cpp/brightness_backend_test.cc` covering the device scoring and the brightness value mapping, built and executed by the Linux CI job
* the tests can also be built through CMake (`-DSCREEN_BRIGHTNESS_LINUX_BUILD_TESTS=ON`, registered with `ctest`) or with `tools/run_backend_tests.sh`, without any extra dependency

## 0.1.0-dev.1

* initial release
