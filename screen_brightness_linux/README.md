# screen_brightness_linux

The Linux federated plugin implementation of the [screen_brightness](https://pub.dev/packages/screen_brightness).

## Backend

Brightness is changed through the first backend that succeeds:

1. `/sys/class/backlight/<device>/brightness` (works on Wayland, needs write access to the device, usually the `video` group or a logind/polkit rule)
2. the X11 XRandR `Backlight` output property
3. the `org.freedesktop.login1` D-Bus `SetBrightness` method

`canChangeSystemBrightness` reports whether a writable backend is actually available. `setSystemScreenBrightness`, `setApplicationScreenBrightness` and `resetApplicationScreenBrightness` throw a `PlatformException` with code `-1` when none of the backends could apply the value, instead of reporting a success that never happened.

Automatic/adaptive brightness (`isAutoBrightness`, `setAutoBrightness`, `onAutoBrightnessChanged`) is only supported where the desktop exposes a toggle. Currently this is GNOME's `org.gnome.settings-daemon.plugins.power ambient-enabled` setting. On other desktops `isAutoBrightness` returns `null` and `setAutoBrightness` throws, so the stream never emits.

While the system or application brightness stream is listened to, the plugin polls the hardware (whenever no application override is active on screen, including while paused) and emits on `onSystemScreenBrightnessChanged` (and `onApplicationScreenBrightnessChanged` when no override is active) when brightness changes outside the app (brightness keys, desktop settings, other applications). The device discovery is cached and only the attributes that change are re-read on each poll.

## Behaviour notes

* `isAutoReset` and `isAnimate` default to `true`, like the other platforms. `setAnimate` is accepted for API parity, but the hardware write is applied immediately and is not animated.
* Captures the current hardware brightness as the system baseline right before the first application override so external changes made while the window is focused are preserved on reset or pause; `system` reads live hardware brightness when no application override is active.
* Losing the window focus (`is-active`) or minimizing is treated as the application leaving the foreground, the same way the Windows implementation treats `WM_ACTIVATEAPP`, so alt-tabbing or opening a system dialog restores the system brightness until the window is focused again. Call `setAutoReset(false)` to opt out; active overrides are still restored when the window is destroyed or the plugin is disposed.
* Event streams emit only when values change (no synthetic initial value on `listen`), matching the other platforms.
* The brightness backends (sysfs, logind, and X11 when its minimum is `0`) floor the written raw value at `1`, because writing `0` turns many panels fully off and leaves the user with a black screen and no way to raise the brightness from the application again.
* A rejected XRandR request is reported as a failed write instead of aborting the process, so the logind fallback still runs.

## Sandbox limitations

Flatpak, Snap and other sandboxed runtimes cannot read or write `/sys/class/backlight`, cannot use the X11 `Backlight` property and are normally not allowed to call `org.freedesktop.login1.Session.SetBrightness` either. Grant the sandbox device access (for example `--device=all` on Flatpak) or keep the `screen_brightness` application brightness override on the Flutter side when the app runs sandboxed.

## Tests

The brightness value mapping and the backlight device scoring live in `linux/brightness_backend.{h,cc}` so they can be unit tested without the Flutter engine or a running desktop session:

```bash
# zero dependencies: builds and runs the test binary with g++ (or $CXX).
# The script is invoked through bash so it works without a checked in exec bit.
bash tools/run_backend_tests.sh

# or through the CMake build that the example already generates.
# These commands are relative to screen_brightness_linux/example, and the build has
# to run once first: `flutter build linux --config-only` does not create the build
# directory on current Flutter versions.
cd example && flutter build linux --debug
cmake -DSCREEN_BRIGHTNESS_LINUX_BUILD_TESTS=ON build/linux/x64/debug
cmake --build build/linux/x64/debug --target screen_brightness_linux_test
(cd build/linux/x64/debug/plugins/screen_brightness_linux && ctest --output-on-failure)
```

`flutter test` does not run them: they cover the native backend, not Dart code. The example app's widget tests (`example/test`) cover the Dart side.

## Usage

This package is [endorsed](https://flutter.dev/docs/development/packages-and-plugins/developing-packages#endorsed-federated-plugin), which means you can simply use `screen_brightness`
normally. This package will be automatically included in your app when you do.

