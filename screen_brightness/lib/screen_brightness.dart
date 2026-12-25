import 'package:flutter/services.dart';
import 'package:screen_brightness_platform_interface/screen_brightness_platform_interface.dart';

/// Plugin for changing screen brightness
class ScreenBrightness {
  /// ScreenBrightness designed as static method collection class
  /// So constructor should not provide to user.
  ScreenBrightness._();

  /// Plugin singleton
  static final ScreenBrightness _instance = ScreenBrightness._();

  /// Returns a singleton instance of [ScreenBrightness].
  ///
  /// [ScreenBrightness] is designed to work as a singleton.
  factory ScreenBrightness() => instance;

  /// Returns a singleton instance of [ScreenBrightness].
  ///
  /// [ScreenBrightness] is designed to work as a singleton.
  static ScreenBrightness get instance => _instance;

  /// Private platform prevent direct access or overriding
  static ScreenBrightnessPlatform get _platform {
    return ScreenBrightnessPlatform.instance;
  }

  /// Clamps [brightness] into the 0.0 - 1.0 range supported by every platform.
  ///
  /// `double.nan` cannot be ordered against the supported range, so it is
  /// rejected with [RangeError] instead of being clamped.
  static double _clampBrightness(double brightness) {
    if (brightness.isNaN) {
      throw RangeError.range(brightness, 0, 1, 'brightness');
    }

    return brightness.clamp(0.0, 1.0).toDouble();
  }

  /// Returns system screen brightness.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This parameter is useful for user to get system screen brightness value
  /// after calling [setSystemScreenBrightness]
  ///
  /// This parameter is useful for user to get system screen brightness value
  /// after calling [resetApplicationScreenBrightness]
  ///
  /// Platform difference:
  /// (iOS)(macOS)(Windows)(Linux): return cached/initial system brightness
  ///
  /// When [_channel.invokeMethod] fails to get system screen brightness, it
  /// throws [PlatformException] with code and message:
  ///
  /// Code: -9, Message: value returns null
  Future<double> get system => _platform.system;

  /// Set system screen brightness with double value.
  ///
  /// The value is clamped into the 0.0 - 1.0 range supported by every platform.
  /// `double.nan` is not clamped, it throws [RangeError] because it cannot be
  /// ordered against the supported range.
  ///
  /// This method is useful for user to change system screen brightness.
  ///
  /// When [_channel.invokeMethod] fails to set system screen brightness, it
  /// throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to change system screen brightness
  /// Failed to set system brightness
  ///
  /// Code: -2, Message: Unexpected error on null brightness
  /// Cannot read parameter from method channel map, or parameter is null
  ///
  /// (Android only) Code: -10, Message: Unexpected error on activity binding
  /// Unexpected error when getting activity, activity may be null
  Future<void> setSystemScreenBrightness(double brightness) =>
      _platform.setSystemScreenBrightness(_clampBrightness(brightness));

  /// Returns stream with system screen brightness changes including
  /// [ScreenBrightness.setSystemScreenBrightness], system control center or
  /// system setting.
  ///
  /// This stream is useful for user to listen to system brightness changes.
  Stream<double> get onSystemScreenBrightnessChanged =>
      _platform.onSystemScreenBrightnessChanged;

  /// Returns application screen brightness value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This parameter is useful for user to get application screen brightness
  /// value after calling [setApplicationScreenBrightness]
  ///
  /// Calling this method after calling [resetApplicationScreenBrightness] may return wrong
  /// value in iOS because UIScreen.main.brightness returns old brightness value
  ///
  /// When [_channel.invokeMethod] fails to get application screen brightness,
  /// it throws [PlatformException] with code and message:
  ///
  /// Code: -9, Message: value returns null
  ///
  /// (Android only) Code: -10, Message: Unexpected error on activity binding
  /// Unexpected error when getting activity, activity may be null
  ///
  /// (Android only) (macOS only) Code: -11, Message: Could not found system
  /// screen brightness value
  /// Unexpected error when getting brightness from Setting using
  /// (Android) Settings.System.SCREEN_BRIGHTNESS
  @Deprecated('refactored to application (will be remove after version 2.1.0)')
  Future<double> get current => application;

  /// Returns application screen brightness value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This parameter is useful for user to get application screen brightness
  /// value after calling [setApplicationScreenBrightness]
  ///
  /// Calling this method after calling [resetApplicationScreenBrightness] may return wrong
  /// value in iOS because UIScreen.main.brightness returns old brightness value
  ///
  /// When [_channel.invokeMethod] fails to get application screen brightness,
  /// it throws [PlatformException] with code and message:
  ///
  /// Code: -9, Message: value returns null
  ///
  /// (Android only) Code: -10, Message: Unexpected error on activity binding
  /// Unexpected error when getting activity, activity may be null
  ///
  /// (Android only) (macOS only) Code: -11, Message: Could not found system
  /// screen brightness value
  /// Unexpected error when getting brightness from Setting using
  /// (Android) Settings.System.SCREEN_BRIGHTNESS
  Future<double> get application => _platform.application;

  /// Set application screen brightness with double value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This method is useful for user to change application screen brightness.
  ///
  /// When [_channel.invokeMethod] fails to set application screen brightness,
  /// it throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to change application screen brightness
  /// Failed to set brightness
  ///
  /// Code: -2, Message: Unexpected error on null brightness
  /// Cannot read parameter from method channel map, or parameter is null
  ///
  /// (Android only) Code: -10, Message: Unexpected error on activity binding
  /// Unexpected error when getting activity, activity may be null
  @Deprecated(
      'refactored to setApplicationScreenBrightness (will be remove after version 2.1.0)')
  Future<void> setScreenBrightness(double brightness) =>
      setApplicationScreenBrightness(brightness);

  /// Set application screen brightness with double value.
  ///
  /// The value is clamped into the 0.0 - 1.0 range supported by every platform,
  /// so negative values are clamped to `0.0` as well. `double.nan` is not
  /// clamped, it throws [RangeError] because it cannot be ordered against the
  /// supported range.
  ///
  /// Call [resetApplicationScreenBrightness] instead of passing `-1` when the
  /// intent is to remove the application brightness override.
  ///
  /// This method is useful for user to change application screen brightness.
  ///
  /// When [_channel.invokeMethod] fails to set application screen brightness,
  /// it throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to change application screen brightness
  /// Failed to set brightness
  ///
  /// Code: -2, Message: Unexpected error on null brightness
  /// Cannot read parameter from method channel map, or parameter is null
  ///
  /// (Android only) Code: -10, Message: Unexpected error on activity binding
  /// Unexpected error when getting activity, activity may be null
  Future<void> setApplicationScreenBrightness(double brightness) =>
      _platform.setApplicationScreenBrightness(_clampBrightness(brightness));

  /// Reset application screen brightness with (Android) -1 or (iOS)system
  /// brightness value.
  ///
  /// This method is useful for user to reset application screen brightness
  /// when user leave the page which has change the application screen
  /// brightness value.
  ///
  /// When [_channel.invokeMethod] fails to get application screen brightness,
  /// it throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to reset application screen brightness
  /// Failed to reset application screen brightness
  ///
  /// Code: -2, Message: Unexpected error on null brightness
  /// System brightness in plugin is null
  ///
  /// (Android only) Code: -10, Message: Unexpected error on activity binding
  /// Unexpected error when getting activity, activity may be null
  @Deprecated(
      'refactored to resetApplicationScreenBrightness (will be remove after version 2.1.0)')
  Future<void> resetScreenBrightness() => resetApplicationScreenBrightness();

  /// Reset application screen brightness with (Android) -1 or (iOS)system
  /// brightness value.
  ///
  /// This method is useful for user to reset application screen brightness
  /// when user leave the page which has change the application screen
  /// brightness value.
  ///
  /// When [_channel.invokeMethod] fails to get application screen brightness,
  /// it throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to reset application screen brightness
  /// Failed to reset application screen brightness
  ///
  /// Code: -2, Message: Unexpected error on null brightness
  /// System brightness in plugin is null
  ///
  /// (Android only) Code: -10, Message: Unexpected error on activity binding
  /// Unexpected error when getting activity, activity may be null
  Future<void> resetApplicationScreenBrightness() =>
      _platform.resetApplicationScreenBrightness();

  /// Returns stream with application screen brightness changes including
  /// [ScreenBrightness.setApplicationScreenBrightness],
  /// [ScreenBrightness.resetApplicationScreenBrightness], system control center
  /// or system setting.
  ///
  /// This stream is useful for user to listen to application brightness changes.
  @Deprecated(
      'refactored to onApplicationScreenBrightnessChanged (will be remove after version 2.1.0)')
  Stream<double> get onCurrentBrightnessChanged =>
      onApplicationScreenBrightnessChanged;

  /// Returns stream with application screen brightness changes including
  /// [ScreenBrightness.setApplicationScreenBrightness],
  /// [ScreenBrightness.resetApplicationScreenBrightness], system control center
  /// or system setting.
  ///
  /// This stream is useful for user to listen to application brightness changes.
  Stream<double> get onApplicationScreenBrightnessChanged =>
      _platform.onApplicationScreenBrightnessChanged;

  /// Returns boolean to identify application screen brightness has changed by
  /// this plugin.
  ///
  /// e.g
  /// [ScreenBrightness.setApplicationScreenBrightness] will make this true
  /// [ScreenBrightness.resetApplicationScreenBrightness] will make this false
  @Deprecated(
      'refactored to hasApplicationScreenBrightnessChanged (will be remove after version 2.1.0)')
  Future<bool> get hasChanged => hasApplicationScreenBrightnessChanged;

  /// Returns boolean to identify application screen brightness has changed by
  /// this plugin.
  ///
  /// e.g
  /// [ScreenBrightness.setApplicationScreenBrightness] will make this true
  /// [ScreenBrightness.resetApplicationScreenBrightness] will make this false
  Future<bool> get hasApplicationScreenBrightnessChanged =>
      _platform.hasApplicationScreenBrightnessChanged;

  /// Returns boolean to identify will auto reset to system brightness when
  /// application lifecycle changed.
  ///
  /// This parameter is useful for user to determinate current state of auto reset.
  ///
  /// Applies on platforms that manage lifecycle restoration (iOS, macOS,
  /// Windows, Linux).
  Future<bool> get isAutoReset => _platform.isAutoReset;

  /// Set auto reset when application lifecycle changed
  ///
  /// This method is useful for user change whether this plugin should auto reset
  /// to system brightness when application lifecycle changed.
  ///
  /// Applies on platforms that manage lifecycle restoration (iOS, macOS,
  /// Windows, Linux).
  Future<void> setAutoReset(bool isAutoReset) =>
      _platform.setAutoReset(isAutoReset);

  /// Returns boolean (nullable) to identify whether system automatic/adaptive
  /// brightness is enabled.
  ///
  /// On platforms that don't support querying this setting this returns null.
  /// Check it before calling [setAutoBrightness].
  Future<bool?> get isAutoBrightness => _platform.isAutoBrightness;

  /// Set system automatic/adaptive brightness on or off.
  ///
  /// On Android this toggles Settings.System.SCREEN_BRIGHTNESS_MODE and requires
  /// the `WRITE_SETTINGS` permission.
  ///
  /// When the platform does not support changing this setting, it throws
  /// [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to change auto brightness mode
  ///
  /// Code: -2, Message: Unexpected error on null isAutoBrightness
  /// Cannot read parameter from method channel map
  ///
  /// (Android only) the same `-1` error is thrown when the `WRITE_SETTINGS`
  /// permission has not been granted yet. The system settings page is opened so
  /// the user can grant the permission and retry.
  Future<void> setAutoBrightness(bool isAutoBrightness) =>
      _platform.setAutoBrightness(isAutoBrightness);

  /// Returns stream with system automatic/adaptive brightness changes
  /// including [ScreenBrightness.setAutoBrightness] and the system settings.
  ///
  /// The stream emits on platforms that support the setting and never emits on
  /// the platforms that don't, so it is safe to listen to on every platform.
  Stream<bool> get onAutoBrightnessChanged => _platform.onAutoBrightnessChanged;

  /// Returns boolean to identify will animate when application screen brightness
  /// changed.
  ///
  /// This parameter is useful for user to determinate will there be animation
  /// transition when application screen brightness changed.
  ///
  /// Currently animates brightness transitions on iOS; accepted for API parity
  /// on other platforms.
  Future<bool> get isAnimate => _platform.isAnimate;

  /// Set will animate when application screen brightness changed.
  ///
  /// This method is useful for user change whether this plugin should animate
  /// when application screen brightness changed.
  ///
  /// Currently animates brightness transitions on iOS; accepted for API parity
  /// on other platforms.
  Future<void> setAnimate(bool isAnimate) => _platform.setAnimate(isAnimate);

  /// Return can change system screen brightness
  ///
  /// This parameter is useful for user to determine whether system brightness
  /// can be changed on the current platform/device (e.g. Android `WRITE_SETTINGS`
  /// permission, Linux backlight backend availability, Windows DDC/CI support).
  Future<bool> get canChangeSystemBrightness =>
      _platform.canChangeSystemBrightness;
}
