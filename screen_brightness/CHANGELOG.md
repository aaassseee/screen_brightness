## Unreleased

### Feature

* add `isAutoBrightness` and `setAutoBrightness` to read and change the system automatic/adaptive brightness across all platforms
  * Android toggles `Settings.System.SCREEN_BRIGHTNESS_MODE` and requires the `WRITE_SETTINGS` permission
  * Linux toggles GNOME's `org.gnome.settings-daemon.plugins.power ambient-enabled` setting and reports unsupported on other desktops
  * iOS, macOS, Windows and OHOS report the setting as unsupported (`isAutoBrightness` returns `null` and `setAutoBrightness` throws `-1`)
  * `setAutoBrightness` reports `-2` when the `isAutoBrightness` argument is missing or not a boolean
* add `onAutoBrightnessChanged` stream, emitting on Android and GNOME Linux and never emitting on unsupported platforms/desktops
* endorse the [screen_brightness_linux](../screen_brightness_linux) federated implementation, so `screen_brightness` now supports Linux automatically
  * Linux uses `/sys/class/backlight`, then X11 XRandR, then logind for brightness
  * `isAutoReset` and `isAnimate` default to `true` and application lifecycle changes reset the brightness like the other platforms
  * `setSystemScreenBrightness`, `setApplicationScreenBrightness` and `resetApplicationScreenBrightness` throw a `PlatformException` with code `-1` when no backend can apply the value (no backlight device, sandbox without device access, ...), so gate the UI with `canChangeSystemBrightness`

### Behavior change

* `ScreenBrightness.setSystemScreenBrightness` and `ScreenBrightness.setApplicationScreenBrightness` now clamp out-of-range values into `0.0` - `1.0` instead of throwing the previously documented `RangeError.range`
  * negative values are clamped to `0.0` on every platform, call `resetApplicationScreenBrightness` to remove the application brightness override instead of passing `-1`
  * `double.nan` is not clamped, it still throws `RangeError.range` because it cannot be ordered against the supported range
  * `ScreenBrightnessPlatform.setSystemScreenBrightness` and `ScreenBrightnessPlatform.setApplicationScreenBrightness` keep throwing `RangeError.range`, the clamping is applied by the `ScreenBrightness` facade before delegating to the platform
* align cross-platform behavior across all six federated plugins:
  * capture live hardware brightness as the system baseline before applying the first application override on iOS, macOS, Windows, and Linux
  * skip hardware/window writes and still emit the current brightness on `onApplicationScreenBrightnessChanged` when `resetApplicationScreenBrightness` is called without an active override
  * restore active application overrides unconditionally on app exit/teardown across iOS, macOS, Windows, and Linux
  * return `-11` consistently when system brightness is unavailable (including Android) with lazy retry on read, and emit change-only events across all streams

### Fix

* read live system brightness from `system` across all platforms when no application override is active, and sync/deduplicate external changes on reactivation even when `isAutoReset` is `false`
* [screen_brightness_ios](../screen_brightness_ios) fix brightness animations stopping before reaching the target value, observe `UIScreen.brightnessDidChangeNotification` while active (with internal animation/write guards to preserve iOS Auto-Brightness), and avoid returning or emitting mid-animation frames
* [screen_brightness_android](../screen_brightness_android) re-sync system and auto-brightness on activity resume and window focus, re-apply active application brightness after configuration changes, guard `ACTION_MANAGE_WRITE_SETTINGS` / `Settings.System.putInt` against uncaught exceptions, and deduplicate auto-brightness observer events
* [screen_brightness_macos](../screen_brightness_macos) poll external brightness changes only while listening to brightness streams and harden IOKit resource cleanup
* [screen_brightness_windows](../screen_brightness_windows) observe external monitor brightness changes in real time on a background polling thread while listening, guard null view handles, refresh monitor brightness ranges, fix `null` channel replies, and fix lifecycle pause/resume state
* [screen_brightness_ohos](../screen_brightness_ohos) refresh system brightness on demand, re-apply active override on ability reattachment, and validate arguments strictly

### Internal

* override the federated packages with `pubspec_overrides.yaml` instead of `dependency_overrides` in `pubspec.yaml`
  * `example/pubspec.yaml` keeps using `dependency_overrides` because a `pubspec_overrides.yaml` only applies to the package it lives in
* publish `screen_brightness_platform_interface` and the six federated packages before `screen_brightness`, because its dependency constraints already require the unreleased versions

## 2.1.12

### Fix

* [screen_brightness_android](../screen_brightness_android) AGP9 with built-in Kotlin disabled not working
* [screen_brightness_android](../screen_brightness_android) bump compileOptions and jvmTarget to Java 17
* [screen_brightness_ios](../screen_brightness_ios) preserve system brightness when there is no application brightness override
* [screen_brightness_ios](../screen_brightness_ios) retain restoration target when resuming without an application override
* [screen_brightness_ios](../screen_brightness_ios) track brightness restoration until animation completes
* [screen_brightness_ios](../screen_brightness_ios) clear pending brightness restoration on non-animated writes

### Internal

* [screen_brightness_ios](../screen_brightness_ios) add native plugin tests for brightness restoration
* [screen_brightness_ios](../screen_brightness_ios) bump example deployment target to iOS 15.0
* update dependency [screen_brightness_android](../screen_brightness_android) version
* update dependency [screen_brightness_ios](../screen_brightness_ios) version

## 2.1.11

### Fix

* [screen_brightness_macos](../screen_brightness_macos) changed minimum version to macOS 10.15 to prevent build error

## 2.1.10

### Fix

* [screen_brightness_android](../screen_brightness_android) AGP9 support not working
* [screen_brightness_ios](../screen_brightness_ios) swift package manager warning
* [screen_brightness_macos](../screen_brightness_macos) swift package manager warning
* [screen_brightness_platform_interface](../screen_brightness_platform_interface) system and currentBrightness return int makes platform interface cast error in ohos plugin

### Internal

* update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version
* [screen_brightness_android](../screen_brightness_android) migrate Kotlin DSL
* [screen_brightness_android](../screen_brightness_android) update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version
* [screen_brightness_ios](../screen_brightness_ios) update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version
* [screen_brightness_macos](../screen_brightness_macos) update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version
* [screen_brightness_ohos](../screen_brightness_ohos) update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version
* [screen_brightness_windows](../screen_brightness_windows) sync plugin native file with lastest flutter plugin example
* update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version

## 2.1.9

* [Android] Add AGP9 support

## 2.1.8

* update dependencies
  * bump federated plugin constraints
  * bump `flutter_lints` constraint
  * [Example/Android] bump `compileSdk`/`targetSdk` to 36, AGP to 8.13.2, Kotlin to 2.3.21

## 2.1.7

* [Android] upgrade Android SDK version AGP (8.6.1), Kotlin (1.9.22), Gradle (8.7) [#74](https://github.com/aaassseee/screen_brightness/pull/74)
* [OHOS] temporary revert migrate to new project structure [#75](https://github.com/aaassseee/screen_brightness/issues/75)

## 2.1.6

* [OHOS] migrate to new project structure [#71](https://github.com/aaassseee/screen_brightness/pull/71)

## 2.1.5

* fixed crash when getting system brightness on custom ROM [#67](https://github.com/aaassseee/screen_brightness/pull/67)

## 2.1.4

* support SMP [#56](https://github.com/aaassseee/screen_brightness/issues/56)

## 2.1.3

* added ohos support [by ErBWs](https://github.com/ErBWs)
* updated resetScreenBrightness deprecated message to correct new method name [by cmenkemeller](https://github.com/cmenkemeller)

## 2.1.2

* updated README about permission on system brightness with Android [#47](https://github.com/aaassseee/screen_brightness/issues/47)
* changed with using application as mush as possible in Android [#45](https://github.com/aaassseee/screen_brightness/issues/45)

## 2.1.1

* fixed iOS and macOS compile errors [#43](https://github.com/aaassseee/screen_brightness/issues/43)

## 2.1.0

* added canChangeSystemBrightness for user to check if system brightness is changeable

## 2.0.1

* [Windows] fixed call HandleWindowProc will lead to crash [#38](https://github.com/aaassseee/screen_brightness/issues/38)

## 2.0.0+2

* updated README.md

## 2.0.0+1

* updated README.md

## 2.0.0

* support changing system brightness [#31](https://github.com/aaassseee/screen_brightness/issues/31) [#32](https://github.com/aaassseee/screen_brightness/issues/32)
* fixed dependency constraint not up-to-date problem [#30](https://github.com/aaassseee/screen_brightness/issues/30) [#33](https://github.com/aaassseee/screen_brightness/issues/33)

## 1.0.1

* added animate boolean

## 1.0.0

* updated minimum supported SDK version to Flutter 3.0/Dart 3.0.
* added static instance method

## 0.2.2+1

* updated topics
* updated dependencies

## 0.2.2

* added Windows support

## 0.2.1

* added macOS support

## 0.2.0

* upgraded dependecies
* changed dependencies version using version range
* updated README.md

## 0.1.4

* added is auto reset boolean for disable auto reset (iOS only)

## 0.1.3

* added has changed boolean

## 0.1.2+2

* updated screen_brightness_ios minimum version

## 0.1.2+1

* separated android and ios to different federated plugins

## 0.1.2

* updated get maximum brightness method in android (ref. [issue](https://github.com/aaassseee/screen_brightness/issues/1) & [solution](https://stackoverflow.com/questions/56203720/how-do-i-detect-the-screen-brightness-range-on-android))

## 0.1.1

* fixed broken repository link in pubspec

## 0.1.0 

(breaking change)
* migrated to [federated plugins](https://docs.google.com/document/d/1LD7QjmzJZLCopUrFAAE98wOUQpjmguyGTN2wd_89Srs)
* fixed issue [#2](https://github.com/aaassseee/screen_brightness/issues/2) by monitoring system brightness
* added onCurrentBrightnessChanged stream

## 0.0.4

* fixed issue [#1](https://github.com/aaassseee/screen_brightness/issues/1) Miui out of range error

## 0.0.3

* removed jcenter
* updated example with route aware

## 0.0.2

* updated pubspec.yaml with more project information

## 0.0.1

* Initial release
