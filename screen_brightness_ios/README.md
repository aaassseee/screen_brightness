# screen_brightness_ios

The iOS federated plugin implementation of the [screen_brightness](https://pub.dev/packages/screen_brightness).

## Behavior notes

* Uses `UIScreen.brightness` and simulates application-scoped brightness via `UIScene` lifecycle callbacks (`sceneWillResignActive`, `sceneDidBecomeActive`, `sceneDidEnterBackground`, `sceneDidDisconnect`).
* Captures the current screen brightness as the system baseline right before the first application override and restores it on scene resignation (when `isAutoReset` is `true`) and unconditionally on scene disconnect. No hardware write is performed during lifecycle transitions or `resetApplicationScreenBrightness` when no application override is active, preserving iOS Auto-Brightness.
* Observes `UIScreen.brightnessDidChangeNotification` for external changes (including iOS Auto-Brightness and Control Center) whenever no application override owns the screen (or while inactive), and reads live screen brightness from `system` when no override is active (preferring any in-flight restore target).
* Supports smooth brightness transitions via `CADisplayLink` when `isAnimate` is `true` (default).
* iOS does not expose an API for system auto-brightness: `isAutoBrightness` returns `null`, `setAutoBrightness` returns error `-1`, and `onAutoBrightnessChanged` never emits.

## Usage

This package is [endorsed](https://flutter.dev/docs/development/packages-and-plugins/developing-packages#endorsed-federated-plugin), which means you can simply use `screen_brightness`
normally. This package will be automatically included in your app when you do.
