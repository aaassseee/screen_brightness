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
  /// System brightness is unavailable on the current device/display
  Future<double> get system => _platform.system;

  /// Set system screen brightness with double value.
  ///
  /// The value is clamped into the 0.0 - 1.0 range supported by every platform.
  /// `double.nan` is not clamped, it throws [RangeError] because it cannot be
  /// ordered against the supported range.
  ///
  /// This method is useful for user to change system screen brightness.
  /// Check [canChangeSystemBrightness] before calling on platforms that require
  /// permissions or hardware support (e.g. Android `WRITE_SETTINGS`, Linux
  /// backlight backend, Windows DDC/CI; unsupported on OHOS).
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
  /// Unexpected error when getting context/window
  Future<void> setSystemScreenBrightness(double brightness) =>
      _platform.setSystemScreenBrightness(_clampBrightness(brightness));

  /// Returns stream with system screen brightness changes including
  /// [ScreenBrightness.setSystemScreenBrightness], system control center or
  /// system setting.
  ///
  /// Emits only when brightness changes (does not emit an initial value on
  /// listen).
  ///
  /// Platform difference for external changes:
  /// - Android: live `ContentObserver` plus re-sync on activity resume and
  ///   window focus.
  /// - iOS: live `UIScreen.brightnessDidChangeNotification` whenever no
  ///   application override owns the screen (or while inactive), plus on resume.
  /// - macOS / Linux: 1 Hz hardware polling while listened to (and on resume;
  ///   paused while focused with an active application override).
  /// - Windows: background-thread hardware polling (2 Hz) while listened to
  ///   (and on resume/reactivation; paused while focused with an active
  ///   application override).
  /// - OHOS: no system brightness change observer API is attached.
  Stream<double> get onSystemScreenBrightnessChanged =>
      _platform.onSystemScreenBrightnessChanged;

  /// Returns application screen brightness value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This parameter is useful for user to get application screen brightness
  /// value after calling [setApplicationScreenBrightness].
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
  /// Brightness could not be read from the system or display
  @Deprecated('refactored to application (will be remove after version 2.1.0)')
  Future<double> get current => application;

  /// Returns application screen brightness value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This parameter is useful for user to get application screen brightness
  /// value after calling [setApplicationScreenBrightness].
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
  /// Brightness could not be read from the system or display
  Future<double> get application => _platform.application;

  /// Set application screen brightness with double value.
  ///
  /// The value is clamped into the 0.0 - 1.0 range supported by every platform.
  /// `double.nan` throws [RangeError].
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
  /// On hardware-brightness platforms (iOS, macOS, Windows, Linux), the current
  /// hardware brightness is captured as the system baseline before applying the
  /// first override so external changes made while focused are preserved.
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
  Future<void> setApplicationScreenBrightness(double brightness) =>
      _platform.setApplicationScreenBrightness(_clampBrightness(brightness));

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
  @Deprecated(
      'refactored to resetApplicationScreenBrightness (will be remove after version 2.1.0)')
  Future<void> resetScreenBrightness() => resetApplicationScreenBrightness();

  /// Reset application screen brightness to the system brightness.
  ///
  /// This method is useful for user to reset application screen brightness
  /// when leaving a page that changed the application screen brightness.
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
  Future<void> resetApplicationScreenBrightness() =>
      _platform.resetApplicationScreenBrightness();

  /// Returns stream with application screen brightness changes including
  /// [ScreenBrightness.setApplicationScreenBrightness],
  /// [ScreenBrightness.resetApplicationScreenBrightness], system control center
  /// or system setting.
  ///
  /// Emits only when brightness changes (does not emit an initial value on
  /// listen).
  @Deprecated(
      'refactored to onApplicationScreenBrightnessChanged (will be remove after version 2.1.0)')
  Stream<double> get onCurrentBrightnessChanged =>
      onApplicationScreenBrightnessChanged;

  /// Returns stream with application screen brightness changes including
  /// [ScreenBrightness.setApplicationScreenBrightness],
  /// [ScreenBrightness.resetApplicationScreenBrightness], system control center
  /// or system setting.
  ///
  /// Emits only when brightness changes (does not emit an initial value on
  /// listen).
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
  /// Defaults to `true` on all platforms.
  ///
  /// Applies to background/focus transitions on platforms that manage lifecycle
  /// restoration (iOS, macOS, Windows, Linux). On those platforms, an active
  /// override is still restored when the app terminates/closes even if
  /// [isAutoReset] is `false`. Android and OHOS use OS-scoped window
  /// brightness and accept this setting for API parity.
  Future<bool> get isAutoReset => _platform.isAutoReset;

  /// Set auto reset when application lifecycle changed.
  ///
  /// Applies to background/focus transitions on platforms that manage lifecycle
  /// restoration (iOS, macOS, Windows, Linux). On those platforms, an active
  /// override is still restored when the app terminates/closes even if
  /// [isAutoReset] is `false`. Android and OHOS use OS-scoped window
  /// brightness and accept this setting for API parity.
  Future<void> setAutoReset(bool isAutoReset) =>
      _platform.setAutoReset(isAutoReset);

  /// Returns boolean (nullable) to identify whether system automatic/adaptive
  /// brightness is enabled.
  ///
  /// Supported on Android and Linux (GNOME). On platforms or desktop
  /// environments that do not expose this setting (iOS, macOS, Windows, OHOS,
  /// non-GNOME Linux), this returns `null`. Check it before calling
  /// [setAutoBrightness].
  Future<bool?> get isAutoBrightness => _platform.isAutoBrightness;

  /// Set system automatic/adaptive brightness on or off.
  ///
  /// Supported on Android (`Settings.System.SCREEN_BRIGHTNESS_MODE`, requiring
  /// `WRITE_SETTINGS`) and Linux (GNOME `ambient-enabled`).
  ///
  /// Throws [PlatformException] with code and message:
  ///
  /// Code: -1, Message: Unable to change auto brightness mode
  /// Unsupported platform/desktop, failed write, or on Android `WRITE_SETTINGS`
  /// has not been granted yet (the system settings page is opened so the user
  /// can grant permission and retry).
  ///
  /// Code: -2, Message: Unexpected error on null isAutoBrightness
  /// Cannot read parameter from method channel map
  Future<void> setAutoBrightness(bool isAutoBrightness) =>
      _platform.setAutoBrightness(isAutoBrightness);

  /// Returns stream with system automatic/adaptive brightness changes
  /// including [ScreenBrightness.setAutoBrightness] and the system settings.
  ///
  /// Emits only when the setting changes (does not emit an initial value on
  /// listen). Emits on platforms that support the setting (Android and GNOME
  /// Linux) and never emits on unsupported platforms, so it is safe to listen
  /// to everywhere.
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
