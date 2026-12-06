# screen_brightness_linux

The Linux federated plugin implementation of the [screen_brightness](https://pub.dev/packages/screen_brightness).

## Backend

Brightness is changed through the first backend that succeeds:

1. `/sys/class/backlight/<device>/brightness` (works on Wayland, needs write access to the device, usually the `video` group or a logind/polkit rule)
2. the X11 XRandR `Backlight` output property
3. the `org.freedesktop.login1` D-Bus `SetBrightness` method

Automatic/adaptive brightness (`isAutoBrightness`, `setAutoBrightness`, `onAutoBrightnessChanged`) is only supported where the desktop exposes a toggle. Currently this is GNOME's `org.gnome.settings-daemon.plugins.power ambient-enabled` setting. On other desktops `isAutoBrightness` returns `null` and `setAutoBrightness` throws, so the stream never emits.

While the system or application brightness stream is listened to, the plugin polls the hardware and emits on `onSystemScreenBrightnessChanged` / `onApplicationScreenBrightnessChanged` when the brightness is changed outside the app (brightness keys, desktop settings, other applications). `canChangeSystemBrightness` reports whether a writable backend (sysfs, X11 XRandR or logind) is currently available.

## Usage

This package is [endorsed](https://flutter.dev/docs/development/packages-and-plugins/developing-packages#endorsed-federated-plugin), which means you can simply use `screen_brightness`
normally. This package will be automatically included in your app when you do.

