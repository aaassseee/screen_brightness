## Unreleased

### Feature

* add `isAutoBrightness` and `setAutoBrightness` (toggles `Settings.System.SCREEN_BRIGHTNESS_MODE`)
* add `onAutoBrightnessChanged` stream and observe `Settings.System.SCREEN_BRIGHTNESS_MODE` so toggles made outside of the plugin are emitted

### Fix

* read live `Settings.System.SCREEN_BRIGHTNESS` in `system` and `resetApplicationScreenBrightness`, and re-sync system/auto brightness on activity resume and window focus so external brightness changes made while away are reflected upon returning to the app
* clamp the incoming non negative brightness into `0.0` - `1.0` before applying it
* `isAutoBrightness` returns null when the system setting is not available instead of failing the call
* fallback to a safe default system brightness when the system setting cannot be read on attach
* handle a null activity by returning `false` from `setWindowsAttributesBrightness` instead of relying on the exception handler

## 2.1.7

### Fix

* AGP9 support not working when built-in Kotlin is disabled
* bump compileOptions and jvmTarget to Java 17

## 2.1.6

### Fix

* AGP9 support not working

### Internal

* migrate Kotlin DSL
* update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version

## 2.1.5

* Added AGP9 support

## 2.1.4

* upgrade Android SDK version AGP (8.13.2), Kotlin (2.3.21), Gradle (8.14.4)
* update Android compileSdk/targetSdk to 36
* update flutter_lints constraints (>=6.0.0 <7.0.0)

## 2.1.3

* upgrade Android SDK version AGP (8.6.1), Kotlin (1.9.22), Gradle (8.7) [#74](https://github.com/aaassseee/screen_brightness/pull/74)

## 2.1.2

* fixed crash when getting system brightness on custom ROM [#67](https://github.com/aaassseee/screen_brightness/pull/67)

## 2.1.1

* use application context as much as possible

## 2.1.0

* added canChangeSystemBrightness for user to check if system brightness is changeable

## 2.0.0

* support changing system brightness [#31](https://github.com/aaassseee/screen_brightness/issues/31) [#32](https://github.com/aaassseee/screen_brightness/issues/32)
* fix dependency constraint not up-to-date problem [#30](https://github.com/aaassseee/screen_brightness/issues/30) [#33](https://github.com/aaassseee/screen_brightness/issues/33)

## 1.0.1

* added animate boolean

## 1.0.0

* updated minimum supported SDK version to Flutter 3.0/Dart 3.0.

## 0.1.0+2

* support AGP 8.0

## 0.1.0+1

* update android gradle version

## 0.1.0

* fixed code warning
* changed dependencies version using version range

## 0.0.4

* updated screen_brightness_platform_interface

## 0.0.3

* added has changed boolean

## 0.0.2

* updated documentation

## 0.0.1

* initial release
