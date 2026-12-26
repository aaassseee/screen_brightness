import 'package:flutter/services.dart';
import 'package:screen_brightness_platform_interface/extension/num_extension.dart';
import 'package:screen_brightness_platform_interface/screen_brightness_platform_interface.dart';

import 'constant/brightness.dart';
import 'constant/method_name.dart';
import 'constant/plugin_channel.dart';

/// Implementation of screen brightness platform interface
class MethodChannelScreenBrightness extends ScreenBrightnessPlatform {
  /// Private application screen brightness changed stream which is listened to
  /// event channel for preventing creating new stream.
  Stream<double>? _onApplicationScreenBrightnessChanged;

  /// Private system screen brightness changed stream which is listened to event
  /// channel for preventing creating new stream.
  Stream<double>? _onSystemScreenBrightnessChanged;

  /// Private auto brightness changed stream which is listened to event channel
  /// for preventing creating new stream.
  Stream<bool>? _onAutoBrightnessChanged;

  /// Returns system screen brightness.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This parameter is useful for user to get system screen brightness value
  /// after calling [setSystemScreenBrightness] or
  /// [resetApplicationScreenBrightness].
  ///
  /// Platform difference:
  /// - Android / OHOS: reads the OS system brightness setting.
  /// - iOS / macOS / Windows / Linux: reads live hardware brightness when no
  ///   application override is active; while an application override is active,
  ///   returns the tracked system brightness baseline (refreshed on resume,
  ///   before the first application override, and via live observation/polling).
  ///
  /// Throws [PlatformException] with code and message:
  ///
  /// Code: -9, Message: value returns null
  ///
  /// Code: -11, Message: Could not found system screen brightness value
  @override
  Future<double> get system async {
    final systemBrightness = await pluginMethodChannel
        .invokeMethod<num>(methodNameGetSystemScreenBrightness);
    if (systemBrightness == null) {
      throw PlatformException(code: "-9", message: "value returns null");
    }

    if (!systemBrightness.isInRange(minBrightness, maxBrightness)) {
      throw RangeError.range(systemBrightness, minBrightness, maxBrightness);
    }

    return systemBrightness.toDouble();
  }

  /// Set system screen brightness with double value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// Throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to change system screen brightness
  /// Failed to set system brightness, missing permission, or unsupported by OS
  ///
  /// Code: -2, Message: Unexpected error on null brightness
  /// Cannot read parameter from method channel map, or parameter is null/NaN
  ///
  /// (Android / Windows) Code: -10, Message: Unexpected error on activity
  /// binding / window handler
  @override
  Future<void> setSystemScreenBrightness(double brightness) async {
    if (!brightness.isInRange(minBrightness, maxBrightness)) {
      throw RangeError.range(brightness, minBrightness, maxBrightness);
    }

    await pluginMethodChannel.invokeMethod(
        methodNameSetSystemScreenBrightness, {"brightness": brightness});
  }

  /// Returns stream with system screen brightness changes including
  /// [setSystemScreenBrightness], system control center or system setting.
  ///
  /// Emits only when brightness changes (does not emit an initial value on
  /// listen).
  @override
  Stream<double> get onSystemScreenBrightnessChanged {
    _onSystemScreenBrightnessChanged ??=
        pluginEventChannelSystemBrightnessChanged
            .receiveBroadcastStream()
            .cast<double>();
    return _onSystemScreenBrightnessChanged!;
  }

  /// Returns application screen brightness value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// Calling this method right after [resetApplicationScreenBrightness] while
  /// an iOS animation is in progress may return an intermediate brightness.
  ///
  /// Throws [PlatformException] with code and message:
  ///
  /// Code: -9, Message: value returns null
  ///
  /// (Android / Windows / OHOS) Code: -10, Message: Unexpected error on
  /// activity / ability binding or window handler
  ///
  /// Code: -11, Message: Could not found application screen brightness
  @override
  Future<double> get application async {
    final currentBrightness = await pluginMethodChannel
        .invokeMethod<num>(methodNameGetApplicationScreenBrightness);
    if (currentBrightness == null) {
      throw PlatformException(code: "-9", message: "value returns null");
    }

    if (!currentBrightness.isInRange(minBrightness, maxBrightness)) {
      throw RangeError.range(currentBrightness, minBrightness, maxBrightness);
    }

    return currentBrightness.toDouble();
  }

  /// Set application screen brightness with double value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// Throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to change application screen brightness
  /// Failed to set brightness
  ///
  /// Code: -2, Message: Unexpected error on null brightness
  /// Cannot read parameter from method channel map, or parameter is null/NaN
  ///
  /// (Android / Windows / OHOS) Code: -10, Message: Unexpected error on
  /// activity / ability binding or window handler
  @override
  Future<void> setApplicationScreenBrightness(double brightness) async {
    if (!brightness.isInRange(minBrightness, maxBrightness)) {
      throw RangeError.range(brightness, minBrightness, maxBrightness);
    }

    await pluginMethodChannel.invokeMethod(
        methodNameSetApplicationScreenBrightness, {"brightness": brightness});
  }

  /// Reset application screen brightness to the system brightness.
  ///
  /// If no application override is active, no hardware/window write is
  /// performed, and the current brightness is still emitted on
  /// [onApplicationScreenBrightnessChanged] when available.
  ///
  /// Throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to reset application screen brightness
  /// Failed to reset application screen brightness
  ///
  /// Code: -2, Message: Unexpected error on null brightness
  /// System brightness baseline is unavailable while resetting an active
  /// override
  ///
  /// (Android / Windows / OHOS) Code: -10, Message: Unexpected error on
  /// activity / ability binding or window handler
  @override
  Future<void> resetApplicationScreenBrightness() async {
    await pluginMethodChannel
        .invokeMethod(methodNameResetApplicationScreenBrightness);
  }

  /// Old API on [onApplicationScreenBrightnessChanged]
  Stream<double> get onApplicationBrightnessChanged =>
      onApplicationScreenBrightnessChanged;

  /// Returns stream with application screen brightness changes including
  /// [setApplicationScreenBrightness], [resetApplicationScreenBrightness],
  /// system control center or system setting.
  ///
  /// Emits only when brightness changes (does not emit an initial value on
  /// listen).
  @override
  Stream<double> get onApplicationScreenBrightnessChanged {
    _onApplicationScreenBrightnessChanged ??=
        pluginEventChannelApplicationBrightnessChanged
            .receiveBroadcastStream()
            .cast<double>();
    return _onApplicationScreenBrightnessChanged!;
  }

  /// Returns boolean to identify application screen brightness has changed by
  /// this plugin.
  ///
  /// e.g
  /// [ScreenBrightness.setApplicationScreenBrightness] will make this true
  /// [ScreenBrightness.resetApplicationScreenBrightness] will make this false
  @override
  Future<bool> get hasApplicationScreenBrightnessChanged async {
    return await pluginMethodChannel.invokeMethod<bool>(
            methodNameHasApplicationScreenBrightnessChanged) ??
        false;
  }

  /// Returns boolean to identify will auto reset to system brightness when
  /// application lifecycle changed.
  ///
  /// Defaults to `true` on all platforms. Applies to background/focus
  /// transitions on platforms that manage lifecycle restoration (iOS, macOS,
  /// Windows, Linux); active overrides are still restored on termination/close.
  @override
  Future<bool> get isAutoReset async {
    return await pluginMethodChannel
            .invokeMethod<bool>(methodNameIsAutoReset) ??
        true;
  }

  /// Set auto reset when application lifecycle changed.
  ///
  /// Applies to background/focus transitions on platforms that manage lifecycle
  /// restoration (iOS, macOS, Windows, Linux); active overrides are still
  /// restored on termination/close.
  @override
  Future<void> setAutoReset(bool isAutoReset) async {
    await pluginMethodChannel
        .invokeMethod(methodNameSetAutoReset, {"isAutoReset": isAutoReset});
  }

  /// Returns boolean (nullable) to identify whether system automatic/adaptive
  /// brightness is enabled.
  ///
  /// Supported on Android and Linux (GNOME). Returns `null` on unsupported
  /// platforms/desktops.
  @override
  Future<bool?> get isAutoBrightness async {
    return await pluginMethodChannel
        .invokeMethod<bool?>(methodNameIsAutoBrightness);
  }

  /// Set system automatic/adaptive brightness on or off.
  ///
  /// Throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to change auto brightness mode
  /// Unsupported platform/desktop, failed write, or on Android `WRITE_SETTINGS`
  /// has not been granted yet
  ///
  /// Code: -2, Message: Unexpected error on null isAutoBrightness
  /// Cannot read parameter from method channel map
  ///
  /// (Android only) Code: -10, Message: Unexpected error on activity binding
  /// Unexpected error when getting context
  @override
  Future<void> setAutoBrightness(bool isAutoBrightness) async {
    await pluginMethodChannel.invokeMethod(
        methodNameSetAutoBrightness, {"isAutoBrightness": isAutoBrightness});
  }

  /// Returns stream with system automatic/adaptive brightness changes
  /// including [setAutoBrightness] and the system settings.
  ///
  /// Emits only when the setting changes (does not emit an initial value on
  /// listen). Emits on Android and GNOME Linux and never emits on unsupported
  /// platforms.
  @override
  Stream<bool> get onAutoBrightnessChanged {
    _onAutoBrightnessChanged ??= pluginEventChannelAutoBrightnessChanged
        .receiveBroadcastStream()
        .cast<bool>();
    return _onAutoBrightnessChanged!;
  }

  /// Returns boolean to identify will animate when application screen brightness
  /// changed.
  ///
  /// This parameter is useful for user to determinate will there be animation
  /// transition when application screen brightness changed.
  ///
  /// Currently animates brightness transitions on iOS; accepted for API parity
  /// on other platforms.
  @override
  Future<bool> get isAnimate async {
    return await pluginMethodChannel.invokeMethod<bool>(methodNameIsAnimate) ??
        true;
  }

  /// Set will animate when application screen brightness changed.
  ///
  /// This method is useful for user change whether this plugin should animate
  /// when application screen brightness changed.
  ///
  /// Currently animates brightness transitions on iOS; accepted for API parity
  /// on other platforms.
  @override
  Future<void> setAnimate(bool isAnimate) async {
    await pluginMethodChannel
        .invokeMethod(methodNameSetAnimate, {"isAnimate": isAnimate});
  }

  /// Return can change system screen brightness
  ///
  /// This parameter is useful for user to determine whether system brightness
  /// can be changed on the current platform/device (e.g. Android `WRITE_SETTINGS`
  /// permission, Linux backlight backend availability, Windows DDC/CI support).
  @override
  Future<bool> get canChangeSystemBrightness async {
    return await pluginMethodChannel
            .invokeMethod(methodNameCanChangeSystemBrightness) ??
        false;
  }
}
