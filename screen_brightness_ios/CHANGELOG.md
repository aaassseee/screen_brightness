## Unreleased

### Feature

* add `isAutoBrightness` and `setAutoBrightness` (reports the setting as unsupported)
* register the `auto_brightness_changed` event channel, it never emits because iOS cannot report the setting
* `setAutoBrightness` reports `-2` when the `isAutoBrightness` argument is missing

### Fix

* observe `UIScreen.brightnessDidChangeNotification` while active (when no application override is set, with internal write/animation guards so iOS Auto-Brightness is preserved), read live brightness from `system` when no override is active, and deduplicate resume emissions
* replace the `Thread.sleep` based brightness animation with `CADisplayLink` so it always ends on the target brightness
* finish a running restore animation when the app enters background, `CADisplayLink` stops ticking there
* stop the running animation when the engine is detached
* clamp the incoming brightness into `0.0` - `1.0` before applying it

## 2.1.5

### Fix

* preserve system brightness when an application override is not set
* retain the restoration target when the app resumes without an application override
* track brightness restoration until the animation completes
* clear pending brightness restoration on non-animated writes

### Internal

* add native plugin tests for brightness restoration
* bump example deployment target to iOS 15.0 and refresh example dependencies

## 2.1.4

### Fix

* swift package manager warning

### Internal

* update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version

## 2.1.3

* support UIScene (multi-window) lifecycle
* bump minimum iOS version to 13.0
* add iOS native plugin tests

## 2.1.2

* support SMP [#56](https://github.com/aaassseee/screen_brightness/issues/56)

## 2.1.1

* fixed iOS compile errors [#43](https://github.com/aaassseee/screen_brightness/issues/43)

## 2.1.0

* added canChangeSystemBrightness for user to check if system brightness is changeable

## 2.0.0

* support changing system brightness [#31](https://github.com/aaassseee/screen_brightness/issues/31) [#32](https://github.com/aaassseee/screen_brightness/issues/32)
* fix dependency constraint not up-to-date problem [#30](https://github.com/aaassseee/screen_brightness/issues/30) [#33](https://github.com/aaassseee/screen_brightness/issues/33)

## 1.0.1

* added animate boolean

## 1.0.0+1

* added iOS privacy manifests

## 1.0.0

* updated minimum supported SDK version to Flutter 3.0/Dart 3.0.

## 0.1.0

* added fade animation when brightness changed
* change dependencies version using version range

## 0.0.5

* added auto reset boolean to prevent auto reset when application lifecycle changed

## 0.0.4

* fixed [#5](https://github.com/aaassseee/screen_brightness/issues/5)

## 0.0.3

* added has changed boolean

## 0.0.2

* fixed build error when using swift version < 5.5 pull [#4](https://github.com/aaassseee/screen_brightness/pull/4)

## 0.0.1

* initial release
