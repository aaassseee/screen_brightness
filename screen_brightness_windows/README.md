# screen_brightness_windows

The Windows federated plugin implementation of the [screen_brightness](https://pub.dev/packages/screen_brightness).

## Behavior notes

* Controls monitor brightness via the Windows Monitor Configuration API (`Dxva2` / DDC/CI) and simulates application-scoped brightness via window lifecycle messages (`WM_ACTIVATEAPP`, `WM_SIZE`, `WM_CLOSE`, `WM_DESTROY`).
* Captures the current monitor brightness as the system baseline right before the first application override and restores it when deactivated/minimized (when `isAutoReset` is `true`) and unconditionally when the window closes or the plugin tears down.
* Refreshes system brightness on application resume (continuous polling is intentionally avoided because DDC/CI I/O adds significant main-thread latency).
* `canChangeSystemBrightness` reports whether a DDC/CI-capable monitor brightness range is available.
* `isAnimate` defaults to `true` and is accepted for API parity.
* Windows does not expose a uniform adaptive brightness API across displays in this plugin: `isAutoBrightness` returns `null`, `setAutoBrightness` returns error `-1`, and `onAutoBrightnessChanged` never emits.

## Usage

This package is [endorsed](https://flutter.dev/docs/development/packages-and-plugins/developing-packages#endorsed-federated-plugin), which means you can simply use `screen_brightness`
normally. This package will be automatically included in your app when you do.

