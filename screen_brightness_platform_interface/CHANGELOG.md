## Unreleased

### Feature

* add `isAutoBrightness` and `setAutoBrightness` to the platform interface and the method channel implementation
* add `onAutoBrightnessChanged` stream to the platform interface and the method channel implementation

### Note

* `setSystemScreenBrightness` and `setApplicationScreenBrightness` keep throwing
  `RangeError.range` for out-of-range values. Clamping out-of-range values is the
  responsibility of the `ScreenBrightness` facade in `screen_brightness`, which
  clamps before delegating here.

## 2.1.2

### Fix

* system and currentBrightness return int makes platform interface cast error in ohos plugin

## 2.1.1

* update `flutter_lints` constraint to `>=6.0.0 <7.0.0`

## 2.1.0

* added canChangeSystemBrightness for user to check if system brightness is changeable

## 2.0.0

* support changing system brightness [#31](https://github.com/aaassseee/screen_brightness/issues/31) [#32](https://github.com/aaassseee/screen_brightness/issues/32)

## 1.0.1

* added animate boolean

## 1.0.0

* updated minimum supported SDK version to Flutter 3.0/Dart 3.0.

## 0.1.0

* changed dependencies version using version range

## 0.0.4

* added auto reset boolean
* downgrade plugin_platform_interface to support variety of version

## 0.0.3

* added has change boolean

## 0.0.2

* fixed broken repository link in pubspec

## 0.0.1

* initial release
