# screen_brightness_android

The Android implementation of [screen_brightness](https://pub.dev/packages/screen_brightness).

## Behavior notes

* Application brightness uses `WindowManager.LayoutParams.screenBrightness`, which is scoped to the activity window by Android (no permissions required).
* System brightness (`setSystemScreenBrightness`) and automatic brightness (`setAutoBrightness`) modify `Settings.System` and require `android.permission.WRITE_SETTINGS`. If permission has not been granted, the system settings screen is opened and error `-1` is returned.
* External changes to `SCREEN_BRIGHTNESS` and `SCREEN_BRIGHTNESS_MODE` are observed via `ContentObserver` and re-synced when the activity resumes or regains window focus; `system` always reads the current `Settings.System.SCREEN_BRIGHTNESS` value.
* `isAutoReset` and `isAnimate` default to `true` and are accepted for API parity.

## Usage

This package is [endorsed](https://flutter.dev/docs/development/packages-and-plugins/developing-packages#endorsed-federated-plugin), which means you can simply use `screen_brightness`
normally. This package will be automatically included in your app when you do.

