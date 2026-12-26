import 'package:plugin_platform_interface/plugin_platform_interface.dart';

import 'method_channel_screen_brightness.dart';

/// Screen brightness platform interface which is implemented with
/// [federated plugins](flutter.dev/go/federated-plugins)
abstract class ScreenBrightnessPlatform extends PlatformInterface {
  /// Default constructor for [ScreenBrightnessPlatform]
  ScreenBrightnessPlatform() : super(token: _token);

  /// The token which [PlatformInterface.verifyToken] needs to be verify
  static final Object _token = Object();

  /// Private instance which will be only create once
  static ScreenBrightnessPlatform _instance = MethodChannelScreenBrightness();

  /// The default instance of [ScreenBrightnessPlatform] to use.
  ///
  /// Defaults to [MethodChannelScreenBrightness].
  static ScreenBrightnessPlatform get instance => _instance;

  /// Platform-specific plugins should set this with their own platform-specific
  /// class that extends [ScreenBrightnessPlatform] when they register themselves.
  static set instance(ScreenBrightnessPlatform instance) {
    PlatformInterface.verifyToken(instance, _token);
    _instance = instance;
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
  Future<double> get system async {
    throw UnimplementedError('system brightness has not been implemented.');
  }

  /// Set system screen brightness with double value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This method is useful for user to change system screen brightness.
  Future<void> setSystemScreenBrightness(double brightness) async {
    throw UnimplementedError(
        'setSystemScreenBrightness(brightness) has not been implemented.');
  }

  /// Returns stream with system screen brightness changes including
  /// [setSystemScreenBrightness], system control center or system setting.
  ///
  /// Emits only when brightness changes (does not emit an initial value on
  /// listen).
  Stream<double> get onSystemScreenBrightnessChanged {
    throw UnimplementedError(
        'onSystemScreenBrightnessChanged has not been implemented.');
  }

  /// Returns application screen brightness value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This parameter is useful for user to get application screen brightness
  /// value after calling [setApplicationScreenBrightness]
  Future<double> get application async {
    throw UnimplementedError(
        'application brightness has not been implemented.');
  }

  /// Set application screen brightness with double value.
  ///
  /// The value should be within 0.0 - 1.0. Otherwise, [RangeError.range] will
  /// be throw.
  ///
  /// This method is useful for user to change application screen brightness.
  Future<void> setApplicationScreenBrightness(double brightness) async {
    throw UnimplementedError(
        'setApplicationScreenBrightness(brightness) has not been implemented.');
  }

  /// Reset application screen brightness to the system brightness.
  ///
  /// If no application override is active, implementations should skip
  /// hardware/window writes and still emit the current brightness on
  /// [onApplicationScreenBrightnessChanged] when available.
  Future<void> resetApplicationScreenBrightness() async {
    throw UnimplementedError(
        'resetApplicationScreenBrightness() has not been implemented.');
  }

  /// Returns stream with application screen brightness changes including
  /// [setApplicationScreenBrightness], [resetApplicationScreenBrightness],
  /// system control center or system setting.
  ///
  /// Emits only when brightness changes (does not emit an initial value on
  /// listen).
  Stream<double> get onApplicationScreenBrightnessChanged {
    throw UnimplementedError(
        'onApplicationScreenBrightnessChanged has not been implemented.');
  }

  /// Returns boolean to identify application screen brightness has changed by
  /// this plugin.
  ///
  /// e.g
  /// [ScreenBrightness.setApplicationScreenBrightness] will make this true
  /// [ScreenBrightness.resetApplicationScreenBrightness] will make this false
  Future<bool> get hasApplicationScreenBrightnessChanged {
    throw UnimplementedError(
        'hasApplicationScreenBrightnessChanged has not been implemented.');
  }

  /// Returns boolean to identify will auto reset to system brightness when
  /// application lifecycle changed.
  ///
  /// This parameter is useful for user to determinate current state of auto reset.
  Future<bool> get isAutoReset async {
    throw UnimplementedError('isAutoReset has not been implemented.');
  }

  /// Set auto reset when application lifecycle changed
  ///
  /// This method is useful for user change whether this plugin should auto reset
  /// to system brightness when application lifecycle changed.
  Future<void> setAutoReset(bool isAutoReset) async {
    throw UnimplementedError('setAutoReset has not been implemented.');
  }

  /// Returns boolean (nullable) to identify whether system automatic/adaptive
  /// brightness is enabled.
  ///
  /// Supported on Android and Linux (GNOME). Returns `null` on platforms or
  /// desktop environments that do not expose this setting.
  Future<bool?> get isAutoBrightness async {
    throw UnimplementedError('isAutoBrightness has not been implemented.');
  }

  /// Set system automatic/adaptive brightness on or off.
  ///
  /// Supported on Android (`Settings.System.SCREEN_BRIGHTNESS_MODE`) and Linux
  /// (GNOME `ambient-enabled`).
  ///
  /// Implementations must report a platform error when the setting cannot be
  /// changed instead of silently ignoring the request.
  Future<void> setAutoBrightness(bool isAutoBrightness) async {
    throw UnimplementedError('setAutoBrightness has not been implemented.');
  }

  /// Returns stream with system automatic/adaptive brightness changes
  /// including [setAutoBrightness] and the system settings.
  ///
  /// Emits only when the setting changes (does not emit an initial value on
  /// listen). Emits on platforms that support the setting and never emits on
  /// the platforms that don't.
  Stream<bool> get onAutoBrightnessChanged {
    throw UnimplementedError(
        'onAutoBrightnessChanged has not been implemented.');
  }

  /// Returns boolean to identify will animate when application screen brightness
  /// change.
  ///
  /// This parameter is useful for user to determinate will there be animation
  /// transition when application screen brightness changed.
  Future<bool> get isAnimate async {
    throw UnimplementedError('isAnimate has not been implemented.');
  }

  /// Set will animate when application screen brightness changed.
  ///
  /// This method is useful for user change whether this plugin should animate
  /// when application screen brightness changed.
  Future<void> setAnimate(bool isAnimate) async {
    throw UnimplementedError('setAnimate has not been implemented.');
  }

  /// Return can change system screen brightness
  ///
  /// This parameter is useful for user to determinate user can change system
  /// brightness.
  Future<bool> get canChangeSystemBrightness async {
    throw UnimplementedError(
        'canChangeSystemBrightness has not been implemented.');
  }
}
