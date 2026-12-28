# screen_brightness

A Flutter plugin for controlling application and system screen brightness with lifecycle auto-reset support.

Changing application brightness requires no extra permissions. Changing system brightness or automatic brightness on Android requires `WRITE_SETTINGS` (and on Linux requires a writable backlight backend, XRandR `Backlight`, or `logind`).

## Platform Behavior & OS Limitations

All platforms share the same API, defaults (`isAutoReset = true`, `isAnimate = true`), error codes (`-1` write failure/unsupported, `-2` invalid/null/`NaN` parameter, `-10` missing activity/ability/window binding, `-11` brightness unavailable), value clamping (`0.0`–`1.0`), and change-only event streams (streams do not emit a synthetic initial value on `listen`).

Where behavior differs, it is driven by OS API limitations:

| Capability | Android | iOS | macOS | Windows | Linux | OHOS |
|---|---|---|---|---|---|---|
| Application brightness scope | OS per-window (`WindowManager`) | Hardware (`UIScreen`) + lifecycle restore | Hardware (IOKit) + lifecycle restore | Hardware (DDC/CI) + lifecycle restore | Hardware (sysfs/XRandR/logind) + lifecycle restore | OS per-window (`window.Window`) |
| `setSystemScreenBrightness` | Supported (`WRITE_SETTINGS`) | Supported | Supported (IOKit displays) | Supported (DDC/CI monitors) | Supported (sysfs / XRandR / logind) | Unsupported (`-1`, `canChangeSystemBrightness == false`) |
| External system change tracking | Live (`ContentObserver`) + on resume/focus | Live (`UIScreen.brightnessDidChangeNotification` when no override is active or while inactive) + on resume | 1 Hz polling while listening + on resume | Background-thread polling (2 Hz) while listening + on resume/reactivation | 1 Hz polling while listening + on resume | Not observed (refreshed on `system` / `reset`) |
| `isAutoReset` & exit restore | Accepted for parity (OS window-scoped) | Restores on pause/resign; always restores on disconnect | Restores on resign; always restores on terminate/teardown | Restores on minimize/deactivate; always restores on close/teardown | Restores on focus loss/minimize; always restores on destroy/dispose | Accepted for parity (OS window-scoped) |
| `isAnimate` | Accepted for parity | Smooth `CADisplayLink` animation | Accepted for parity | Accepted for parity | Accepted for parity | Accepted for parity |
| `isAutoBrightness` / `setAutoBrightness` / `onAutoBrightnessChanged` | Supported (`WRITE_SETTINGS` to write) | Unsupported (`null` / `-1` / empty stream) | Unsupported (`null` / `-1` / empty stream) | Unsupported (`null` / `-1` / empty stream) | GNOME only (`null` / `-1` / empty stream on other desktops) | Unsupported (`null` / `-1` / empty stream) |

Additional cross-platform notes:
* On hardware-brightness platforms (iOS, macOS, Windows, Linux), the plugin captures the current hardware brightness as the system baseline right before applying the first application override so external changes made while the app is focused are preserved on reset or pause.
* Calling `resetApplicationScreenBrightness` when no override is active performs no hardware/window write and still emits the current brightness on `onApplicationScreenBrightnessChanged` when available.
* On Linux, raw hardware writes are floored at `1` (instead of `0`) to prevent turning laptop backlights completely off.

### Linux support

Linux is supported through the [screen_brightness_linux](../screen_brightness_linux) federated implementation, so no extra dependency is needed.

* the brightness is changed through `/sys/class/backlight` when it is writable, falling back to the X11 XRandR `Backlight` property and then the logind D-Bus API
* `canChangeSystemBrightness` reflects whether a writable backend is actually available, and the `set*ScreenBrightness` methods throw `-1` when none of the backends could apply the value
* automatic brightness (`isAutoBrightness` / `setAutoBrightness` / `onAutoBrightnessChanged`) is only available where the desktop exposes a toggle; currently that is GNOME's `org.gnome.settings-daemon.plugins.power ambient-enabled` setting. On other desktops `isAutoBrightness` returns `null` and `setAutoBrightness` throws, so the stream never emits
* while a brightness stream is listened to, changes made outside the app (brightness keys, desktop settings, other applications) are reported as well
* sandboxed runtimes (Flatpak/Snap) cannot reach any of those backends without extra permissions, see the [package README](../screen_brightness_linux/README.md#sandbox-limitations)

## Getting Started
### Install
Add the following lines in your pubspec.yaml file

```yaml
  screen_brightness: ^latest_version
```

latest_version:\
[![pub package](https://img.shields.io/pub/v/screen_brightness.svg)](https://pub.dartlang.org/packages/screen_brightness)

To adjust the system brightness on Android, add the following permission in your `AndroidManifest.xml` file
```xml
<!-- You must also ensure that the `xmlns:tools="http://schemas.android.com/tools"` namespace has been 
    added to your <manifest> tag
-->
<uses-permission android:name="android.permission.WRITE_SETTINGS" tools:ignore="ProtectedPermissions"/>
```



### API
#### System brightness
```dart
Future<double> get systemBrightness async {
  try {
    return await ScreenBrightness.instance.system;
  } catch (e) {
    print(e);
    throw 'Failed to get system brightness';
  }
}
```
#### Set system brightness
```dart
  Future<void> setSystemBrightness(double brightness) async {
  try {
    await ScreenBrightness.instance.setSystemScreenBrightness(brightness);
  } catch (e) {
    debugPrint(e.toString());
    throw 'Failed to set system brightness';
  }
}
```

`brightness` is clamped into `0.0` - `1.0` before it is applied, so out of range
values are accepted instead of being rejected. `double.nan` is the exception, it
throws a `RangeError`.

#### Application brightness
```dart
Future<double> get applicationBrightness async {
  try {
    return await ScreenBrightness.instance.application;
  } catch (e) {
    print(e);
    throw 'Failed to get application brightness';
  }
}
```
#### Set application brightness
```dart
Future<void> setApplicationBrightness(double brightness) async {
  try {
    await ScreenBrightness.instance
        .setApplicationScreenBrightness(brightness);
  } catch (e) {
    debugPrint(e.toString());
    throw 'Failed to set application brightness';
  }
}
```

`brightness` is clamped into `0.0` - `1.0` before it is applied, so negative
values are clamped to `0.0` as well. Use `resetApplicationScreenBrightness` to
remove the override instead of passing `-1`. `double.nan` throws a `RangeError`.

#### Reset application brightness
```dart
  Future<void> resetApplicationBrightness() async {
  try {
    await ScreenBrightness.instance.resetApplicationScreenBrightness();
  } catch (e) {
    debugPrint(e.toString());
    throw 'Failed to reset application brightness';
  }
}
```
#### System brightness changed stream
```dart
@override
Widget build(BuildContext context) {
  return StreamBuilder<double>(
    stream:
    ScreenBrightness.instance.onSystemScreenBrightnessChanged,
    builder: (context, snapshot) {
      double changedSystemBrightness = systemBrightness;
      if (snapshot.hasData) {
        changedSystemBrightness = snapshot.data!;
      }
      
      return Text('system brightness $changedSystemBrightness');
    },
  );
}
```
#### Application brightness changed stream
```dart
@override
Widget build(BuildContext context) {
  return StreamBuilder<double>(
    stream:
    ScreenBrightness.instance.onApplicationScreenBrightnessChanged,
    builder: (context, snapshot) {
      double changedApplicationBrightness = applicationBrightness;
      if (snapshot.hasData) {
        changedApplicationBrightness = snapshot.data!;
      }

      return Text('application brightness $changedApplicationBrightness');
    },
  );
}
```
#### Has application brightness changed
```dart
@override
Widget build(BuildContext context) {
  return FutureBuilder<bool>(
    future: ScreenBrightness.instance.hasApplicationScreenBrightnessChanged,
    builder: (context, snapshot) {
      return Text(
          'Application brightness has changed via plugin: ${snapshot.data}');
    },
  );
}
```

#### Auto reset
```dart
bool isAutoReset = true;

Future<void> getIsAutoResetSetting() async {
  final isAutoReset = await ScreenBrightness.instance.isAutoReset;
  setState(() {
    this.isAutoReset = isAutoReset;
  });
}

@override
Widget build(BuildContext context) {
  return Switch(
    value: isAutoReset,
    onChanged: (value) async {
      await ScreenBrightness.instance.setAutoReset(value);
      await getIsAutoResetSetting();
    },
  );
}
```

#### Auto brightness
```dart
bool? isAutoBrightness;
StreamSubscription<bool>? isAutoBrightnessSubscription;

@override
void initState() {
  super.initState();
  getIsAutoBrightnessSetting();
  // Keeps the switch in sync when auto brightness is toggled outside of the
  // app, e.g. from the system settings or the quick settings tile.
  isAutoBrightnessSubscription =
      ScreenBrightness.instance.onAutoBrightnessChanged.listen((value) {
    setState(() {
      isAutoBrightness = value;
    });
  });
}

@override
void dispose() {
  isAutoBrightnessSubscription?.cancel();
  super.dispose();
}

Future<void> getIsAutoBrightnessSetting() async {
  final isAutoBrightness = await ScreenBrightness.instance.isAutoBrightness;
  setState(() {
    this.isAutoBrightness = isAutoBrightness;
  });
}

@override
Widget build(BuildContext context) {
  // null means the platform cannot report or change this setting.
  if (isAutoBrightness == null) {
    return const Text('Auto brightness is not supported');
  }
  return Switch(
    value: isAutoBrightness!,
    onChanged: (value) async {
      try {
        await ScreenBrightness.instance.setAutoBrightness(value);
      } on PlatformException {
        // On Android the `WRITE_SETTINGS` settings page was just opened,
        // call `getIsAutoBrightnessSetting` again after the user grants it.
      }
      await getIsAutoBrightnessSetting();
    },
  );
}
```

`isAutoBrightness` returns `null` on platforms/desktops that cannot report the
setting (iOS, macOS, Windows, OHOS, non-GNOME Linux) and on Android when the
system setting is not available.

`setAutoBrightness` throws a `PlatformException` with code `-1` and message
`Unable to change auto brightness mode` when the platform cannot change the
setting, so check `isAutoBrightness` before calling it. On Android the same error
is thrown when the `WRITE_SETTINGS` permission has not been granted yet, the
system settings page is opened so the user can grant the permission and retry.

It also throws a `PlatformException` with code `-2` and message
`Unexpected error on null isAutoBrightness` when the `isAutoBrightness` argument
is missing.

#### Auto brightness changed stream
```dart
@override
Widget build(BuildContext context) {
  return StreamBuilder<bool>(
    stream: ScreenBrightness.instance.onAutoBrightnessChanged,
    builder: (context, snapshot) {
      return Text('Auto brightness: ${snapshot.data}');
    },
  );
}
```

`onAutoBrightnessChanged` emits whenever the setting changes (it does not emit
an initial value on listen), including changes made by
`ScreenBrightness.setAutoBrightness` and by the system settings or quick
settings tile.

The stream only emits on platforms that support the setting (Android and GNOME
Linux). On unsupported platforms/desktops (iOS, macOS, Windows, OHOS, non-GNOME
Linux) it is an empty stream that never emits, so it is safe to listen to it on
every platform.

#### Can change system brightness
```dart

bool canChangeSystemBrightness = true;

Future<void> getCanChangeSystemBrightness() async {
  final canChangeSystemBrightness = await ScreenBrightness.instance.canChangeSystemBrightness;
  setState(() {
    this.canChangeSystemBrightness = canChangeSystemBrightness;
  });
}

@override
Widget build(BuildContext context) {
  return Switch(
    value: canChangeSystemBrightness,
    onChanged: (value) {},
  );
}
```

### Usage

* You may also use this plugin with [wakelock](https://pub.dev/packages/wakelock) to prevent screen sleep

## Maintainer

[Jack Liu](https://github.com/aaassseee)