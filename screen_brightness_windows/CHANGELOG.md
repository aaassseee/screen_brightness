## Unreleased

### Feature

* add `isAutoBrightness` and `setAutoBrightness` (reports the setting as unsupported)
* register the `auto_brightness_changed` event channel, it never emits because Windows cannot report the setting
* `setAutoBrightness` reports `-2` when the `isAutoBrightness` argument is missing

### Fix

* observe external system brightness changes in real time on a background polling thread while brightness streams are listened to, and read live monitor brightness from `system` when no application override is active
* clamp the incoming brightness into `0.0` - `1.0` before applying it
* report `-2` instead of throwing when the `brightness`, `isAutoReset` or `isAnimate` argument is missing or has the wrong type

## 2.1.2

### Internal

* sync plugin native file with lastest flutter plugin example
* update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version

## 2.1.1

* update flutter_lints constraints (>=6.0.0 <7.0.0)

## 2.1.0

* added canChangeSystemBrightness for user to check if system brightness is changeable

## 2.0.1

* fix call HandleWindowProc will lead to crash [#38](https://github.com/aaassseee/screen_brightness/issues/38)

## 2.0.0

* support changing system brightness [#31](https://github.com/aaassseee/screen_brightness/issues/31) [#32](https://github.com/aaassseee/screen_brightness/issues/32)
* fix dependency constraint not up-to-date problem [#30](https://github.com/aaassseee/screen_brightness/issues/30) [#33](https://github.com/aaassseee/screen_brightness/issues/33)

## 1.0.1

* added animate boolean

## 1.0.0

* updated minimum supported SDK version to Flutter 3.0/Dart 3.0.

## 0.1.3

* removed all delete pointer code due to crash [#23](https://github.com/aaassseee/screen_brightness/issues/23)

## 0.1.2

* fixed release windows object pointer crash [#23](https://github.com/aaassseee/screen_brightness/issues/23)

## 0.1.1

* fixed startup crash [#12](https://github.com/aaassseee/screen_brightness/issues/12)

## 0.1.0 [broken build]

* pub release

## 0.1.0-dev.2 [broken build]

* code clean up
* support application lifecycle reset

## 0.1.0-dev.1 [broken build]

* initial release.
