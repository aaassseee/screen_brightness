## Unreleased

### Feature

* add `isAutoBrightness` and `setAutoBrightness` (reports the setting as unsupported)
* register the `auto_brightness_changed` event channel, it never emits because OHOS cannot report the setting
* `setAutoBrightness` reports `-2` when the `isAutoBrightness` argument is missing

### Fix

* treat a non numeric brightness argument as an error instead of applying `NaN`
* clamp the incoming non negative brightness into `0.0` - `1.0` before applying it
* keep the cached application brightness and the emitted stream event in sync with the applied value
* report `hasApplicationScreenBrightnessChanged` as false again after `resetApplicationScreenBrightness`
* attach the stream handler to the system brightness changed event channel instead of the application one

## 2.1.4

### Internal

* update dependency [screen_brightness_platform_interface](../screen_brightness_platform_interface) version

## 2.1.3

* re-apply OHOS project structure migration (align with latest tooling)
* update minimum supported Flutter OHOS SDK constraint (now requires `>=3.27.4-ohos-1.0.5`)
* update OHOS project config/build files (hvigor/oh-package/build-profile, min target)
* refresh example project config and dependency lockfiles

## 2.1.2

* temporary revert migrate to new project structure [#75](https://github.com/aaassseee/screen_brightness/issues/75)

## 2.1.1

* migrate to new project structure [#71](https://github.com/aaassseee/screen_brightness/pull/71)

## 2.1.0

* initial release
