## Unreleased

### Feature

* add `isAutoBrightness` and `setAutoBrightness` (reports the setting as unsupported)
* register the `auto_brightness_changed` event channel, it never emits because macOS cannot report the setting
* `setAutoBrightness` reports `-2` when the `isAutoBrightness` argument is missing

### Fix

* read live display brightness from `system` when no application override is active, deduplicate activation emissions, sync on reactivation even when `isAutoReset` is `false`, and poll only while a brightness stream listener is attached
* clamp the incoming brightness into `0.0` - `1.0` before applying it

## 2.1.4

### Fix

* changed minimum version to macOS 10.15 to prevent build error

## 2.1.3

### Fix

* swift package manager warning

### Internal

* update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version

## 2.1.2

* update macOS example app lifecycle template (use `@main` and support secure restorable state)

## 2.1.1

* fixed compile errors [#43](https://github.com/aaassseee/screen_brightness/issues/43)

## 2.1.0

* added canChangeSystemBrightness for user to check if system brightness is changeable

## 2.0.0

* support changing system brightness [#31](https://github.com/aaassseee/screen_brightness/issues/31) [#32](https://github.com/aaassseee/screen_brightness/issues/32)
* fix dependency constraint not up-to-date problem [#30](https://github.com/aaassseee/screen_brightness/issues/30) [#33](https://github.com/aaassseee/screen_brightness/issues/33)

## 1.0.1

* added animate boolean

## 1.0.0

* updated minimum supported SDK version to Flutter 3.0/Dart 3.0.

## 0.1.0+1

* fixed repository link

## 0.1.0

* macos stable release

## 0.1.0-dev.1

* updated dependencies
* change dependencies version using version range
* support auto reset with application life cycle changes

## 0.0.1-dev.2

* added has changed boolean

## 0.0.1-dev.1

* initial pre release
