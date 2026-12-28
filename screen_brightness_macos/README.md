# screen_brightness_macos

The macOS federated plugin implementation of the [screen_brightness](https://pub.dev/packages/screen_brightness).

## Behavior notes

* Controls display brightness through IOKit (`IODisplayConnect`) and simulates application-scoped brightness via `NSApplication` lifecycle notifications.
* Captures the current display brightness as the system baseline right before the first application override and restores it when the app resigns active (when `isAutoReset` is `true`) and unconditionally on application termination/teardown.
* Polls hardware brightness at 1 Hz while `onSystemScreenBrightnessChanged` or `onApplicationScreenBrightnessChanged` has an active listener (when no application override owns the display, including while inactive), refreshes on application activation, and reads live hardware brightness from `system` when no override is active.
* `isAnimate` defaults to `true` and is accepted for API parity (writes apply immediately).
* macOS does not expose a public API for automatic brightness in this plugin: `isAutoBrightness` returns `null`, `setAutoBrightness` returns error `-1`, and `onAutoBrightnessChanged` never emits.

## Usage

This package is [endorsed](https://flutter.dev/docs/development/packages-and-plugins/developing-packages#endorsed-federated-plugin), which means you can simply use `screen_brightness`
normally. This package will be automatically included in your app when you do.

