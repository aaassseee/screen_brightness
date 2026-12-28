# screen_brightness_ohos

The OpenHarmony (OHOS) federated plugin implementation of [screen_brightness](https://pub.dev/packages/screen_brightness).

## Behavior notes

* Application brightness uses `window.Window.setWindowBrightness`, which is scoped to the application window by OpenHarmony.
* System brightness is read via `@ohos.settings` (`SCREEN_BRIGHTNESS_STATUS`) on demand. Changing system brightness is not supported (`canChangeSystemBrightness` returns `false` and `setSystemScreenBrightness` returns error `-1`).
* OpenHarmony does not attach a live system brightness or automatic brightness observer in this plugin: `isAutoBrightness` returns `null`, `setAutoBrightness` returns error `-1`, and `onSystemScreenBrightnessChanged` / `onAutoBrightnessChanged` do not emit external changes.
* `isAutoReset` and `isAnimate` default to `true` and are accepted for API parity.

## Usage

This package is [endorsed](https://flutter.dev/docs/development/packages-and-plugins/developing-packages#endorsed-federated-plugin), which means you can simply use `screen_brightness`
normally. This package will be automatically included in your app when you do.
