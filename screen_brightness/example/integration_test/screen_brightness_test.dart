import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:integration_test/integration_test.dart';
import 'package:screen_brightness/screen_brightness.dart';

/// Cross-platform integration tests covering all 6 endorsed platforms:
/// Android, iOS, macOS, Windows, Linux, and OpenHarmony (OHOS).
///
/// Run from `screen_brightness/example`:
///   flutter test integration_test/screen_brightness_test.dart -d <device_id>
void main() {
  IntegrationTestWidgetsFlutterBinding.ensureInitialized();

  const rawChannel = MethodChannel('github.com/aaassseee/screen_brightness');
  final screenBrightness = ScreenBrightness.instance;

  // Match OHOS by enum name so this file compiles on both standard Flutter
  // SDKs and Flutter OHOS SDKs without referencing a non-standard enum value.
  final isAndroid = !kIsWeb && defaultTargetPlatform == TargetPlatform.android;
  final isIos = !kIsWeb && defaultTargetPlatform == TargetPlatform.iOS;
  final isMacos = !kIsWeb && defaultTargetPlatform == TargetPlatform.macOS;
  final isWindows = !kIsWeb && defaultTargetPlatform == TargetPlatform.windows;
  final isLinux = !kIsWeb && defaultTargetPlatform == TargetPlatform.linux;
  final isOhos = !kIsWeb && defaultTargetPlatform.name == 'ohos';

  // Android and OHOS scope application brightness to the OS window without
  // requiring system-brightness write permission.
  final hasWindowScopedAppBrightness = isAndroid || isOhos;

  // Platforms whose OS APIs do not expose automatic/adaptive brightness.
  final isAutoBrightnessUnsupported = isIos || isMacos || isWindows || isOhos;

  Future<PlatformException> expectPlatformError(
    Future<Object?> Function() action, {
    required String code,
    required String message,
  }) async {
    try {
      await action();
      fail('Expected PlatformException($code, $message), but call succeeded');
    } on PlatformException catch (e) {
      expect(e.code, code);
      expect(e.message, message);
      return e;
    }
  }

  testWidgets('defaults, toggles, auto-brightness parity, and unknown method', (
    tester,
  ) async {
    expect(await screenBrightness.isAutoReset, isTrue);
    await screenBrightness.setAutoReset(false);
    expect(await screenBrightness.isAutoReset, isFalse);
    await screenBrightness.setAutoReset(true);
    expect(await screenBrightness.isAutoReset, isTrue);

    expect(await screenBrightness.isAnimate, isTrue);
    await screenBrightness.setAnimate(false);
    expect(await screenBrightness.isAnimate, isFalse);
    await screenBrightness.setAnimate(true);
    expect(await screenBrightness.isAnimate, isTrue);

    expect(
      await screenBrightness.hasApplicationScreenBrightnessChanged,
      isFalse,
    );

    // Verify void setters return null over the platform channel (not false).
    expect(
      await rawChannel.invokeMethod('setAutoReset', {'isAutoReset': true}),
      isNull,
    );
    expect(
      await rawChannel.invokeMethod('setAnimate', {'isAnimate': true}),
      isNull,
    );

    final isAutoBrightness = await screenBrightness.isAutoBrightness;
    debugPrint(
      '[INTEGRATION TEST] platform=${defaultTargetPlatform.name} '
      'isAutoBrightness=$isAutoBrightness',
    );
    if (isAutoBrightnessUnsupported) {
      expect(isAutoBrightness, isNull);
    }
    if (isAutoBrightness == null) {
      await expectPlatformError(
        () => screenBrightness.setAutoBrightness(true),
        code: '-1',
        message: 'Unable to change auto brightness mode',
      );
    }

    if (isOhos) {
      expect(await screenBrightness.canChangeSystemBrightness, isFalse);
    }

    await expectLater(
      () => rawChannel.invokeMethod('nonExistentMethod'),
      throwsA(isA<MissingPluginException>()),
    );
  }, skip: kIsWeb);

  testWidgets('raw method channel and Dart NaN argument validation', (
    tester,
  ) async {
    await expectLater(
      () => screenBrightness.setSystemScreenBrightness(double.nan),
      throwsA(isA<RangeError>()),
    );
    await expectLater(
      () => screenBrightness.setApplicationScreenBrightness(double.nan),
      throwsA(isA<RangeError>()),
    );

    for (final method in [
      'setSystemScreenBrightness',
      'setApplicationScreenBrightness',
    ]) {
      for (final args in <Object?>[
        null,
        <String, Object?>{},
        {'brightness': null},
        {'brightness': true},
        {'brightness': double.nan},
      ]) {
        await expectPlatformError(
          () => rawChannel.invokeMethod(method, args),
          code: '-2',
          message: 'Unexpected error on null brightness',
        );
      }
    }

    for (final entry in <String, List<Object?>>{
      'setAutoReset': [
        null,
        <String, Object?>{},
        {'isAutoReset': 'true'},
      ],
      'setAnimate': [
        null,
        <String, Object?>{},
        {'isAnimate': 1},
      ],
      'setAutoBrightness': [
        null,
        <String, Object?>{},
        {'isAutoBrightness': 1},
      ],
    }.entries) {
      final expectedMessage = switch (entry.key) {
        'setAutoReset' => 'Unexpected error on null isAutoReset',
        'setAnimate' => 'Unexpected error on null isAnimate',
        'setAutoBrightness' => 'Unexpected error on null isAutoBrightness',
        _ => throw StateError('Unexpected method ${entry.key}'),
      };
      for (final args in entry.value) {
        await expectPlatformError(
          () => rawChannel.invokeMethod(entry.key, args),
          code: '-2',
          message: expectedMessage,
        );
      }
    }
  }, skip: kIsWeb);

  testWidgets('event streams are change-only (no initial emit on listen)', (
    tester,
  ) async {
    final sysEvents = <double>[];
    final appEvents = <double>[];
    final autoEvents = <bool>[];

    final sub1 = screenBrightness.onSystemScreenBrightnessChanged.listen(
      sysEvents.add,
    );
    final sub2 = screenBrightness.onApplicationScreenBrightnessChanged.listen(
      appEvents.add,
    );
    final sub3 = screenBrightness.onAutoBrightnessChanged.listen(
      autoEvents.add,
    );

    await Future<void>.delayed(const Duration(milliseconds: 250));
    expect(sysEvents, isEmpty);
    expect(appEvents, isEmpty);
    expect(autoEvents, isEmpty);

    await sub1.cancel();
    await sub2.cancel();
    await sub3.cancel();
  }, skip: kIsWeb);

  testWidgets('live brightness read, write, override isolation, and reset', (
    tester,
  ) async {
    final canChangeSystem = await screenBrightness.canChangeSystemBrightness;
    final canChangeApp = canChangeSystem || hasWindowScopedAppBrightness;
    debugPrint(
      '[INTEGRATION TEST] platform=${defaultTargetPlatform.name} '
      'canChangeSystemBrightness=$canChangeSystem '
      'canChangeApp=$canChangeApp',
    );

    // Hardware-brightness platform with no writable display/backend
    // (e.g. non-DDC/CI Windows monitor, Apple Silicon IOKit, sandboxed Linux).
    if (!canChangeApp) {
      // Reset with no active override must still succeed (not throw -2).
      expect(
        await rawChannel.invokeMethod('resetApplicationScreenBrightness'),
        isNull,
      );
      expect(
        await screenBrightness.hasApplicationScreenBrightnessChanged,
        isFalse,
      );
      await expectPlatformError(
        () => screenBrightness.setSystemScreenBrightness(0.5),
        code: '-1',
        message: 'Unable to change system screen brightness',
      );
      await expectPlatformError(
        () => screenBrightness.setApplicationScreenBrightness(0.5),
        code: '-1',
        message: 'Unable to change application screen brightness',
      );
      return;
    }

    final initialSystem = await screenBrightness.system;
    final initialApp = await screenBrightness.application;
    debugPrint(
      '[INTEGRATION TEST] initial system=$initialSystem, '
      'application=$initialApp',
    );
    expect(initialSystem, inInclusiveRange(0.0, 1.0));
    expect(initialApp, inInclusiveRange(0.0, 1.0));

    // Pick two distinct targets separated from initialSystem and each other.
    final double targetApp;
    final double targetSys;
    if (initialSystem >= 0.5) {
      targetApp = (initialSystem - 0.20).clamp(0.10, 0.80);
      targetSys = (initialSystem - 0.10).clamp(0.20, 0.90);
    } else {
      targetApp = (initialSystem + 0.20).clamp(0.20, 0.90);
      targetSys = (initialSystem + 0.10).clamp(0.10, 0.80);
    }

    // Linux floors raw backlight writes at 1 instead of 0 to prevent blanking
    // laptop panels, so a 0.0 write may read back as 1/max (e.g. up to ~0.15
    // on low-step ACPI backlights).
    final minBrightnessUpperBound = isLinux ? 0.15 : 0.02;

    final eventOrder = <String>[];
    final sysEvents = <double>[];
    final appEvents = <double>[];

    final subSys = screenBrightness.onSystemScreenBrightnessChanged.listen((v) {
      sysEvents.add(v);
      eventOrder.add('system:$v');
    });
    final subApp = screenBrightness.onApplicationScreenBrightnessChanged.listen(
      (v) {
        appEvents.add(v);
        eventOrder.add('application:$v');
      },
    );

    try {
      // Disable animation during assertions so iOS writes settle immediately.
      await screenBrightness.setAnimate(false);

      // 1. Reset without an active override: succeeds and emits current value.
      expect(
        await rawChannel.invokeMethod('resetApplicationScreenBrightness'),
        isNull,
      );
      await Future<void>.delayed(const Duration(milliseconds: 100));
      expect(
        await screenBrightness.hasApplicationScreenBrightnessChanged,
        isFalse,
      );
      expect(appEvents, hasLength(1));
      expect(appEvents.last, closeTo(initialApp, 0.02));
      expect(sysEvents, isEmpty);

      // 2. Apply an application override and verify negative clamping stays
      //    active (does not clear the override).
      expect(
        await rawChannel.invokeMethod('setApplicationScreenBrightness', {
          'brightness': targetApp,
        }),
        isNull,
      );
      await Future<void>.delayed(const Duration(milliseconds: 100));
      expect(
        await screenBrightness.hasApplicationScreenBrightnessChanged,
        isTrue,
      );
      expect(await screenBrightness.application, closeTo(targetApp, 0.02));
      expect(appEvents.last, closeTo(targetApp, 0.02));
      expect(sysEvents, isEmpty);

      expect(
        await rawChannel.invokeMethod('setApplicationScreenBrightness', {
          'brightness': -0.5,
        }),
        isNull,
      );
      await Future<void>.delayed(const Duration(milliseconds: 100));
      expect(
        await screenBrightness.hasApplicationScreenBrightnessChanged,
        isTrue,
      );
      expect(
        await screenBrightness.application,
        inInclusiveRange(0.0, minBrightnessUpperBound),
      );
      expect(appEvents.last, closeTo(0.0, 0.02));

      await screenBrightness.setApplicationScreenBrightness(targetApp);
      await Future<void>.delayed(const Duration(milliseconds: 100));

      if (!canChangeSystem) {
        // On OHOS, setSystemScreenBrightness is unsupported by OS API (-1).
        // On Android without WRITE_SETTINGS, skip calling it so the system
        // settings screen is not launched during automated runs.
        if (isOhos) {
          await expectPlatformError(
            () => screenBrightness.setSystemScreenBrightness(targetSys),
            code: '-1',
            message: 'Unable to change system screen brightness',
          );
        }

        await screenBrightness.resetApplicationScreenBrightness();
        await Future<void>.delayed(const Duration(milliseconds: 100));
        expect(
          await screenBrightness.hasApplicationScreenBrightnessChanged,
          isFalse,
        );
        expect(
          await screenBrightness.application,
          closeTo(initialSystem, 0.02),
        );
        expect(appEvents.last, closeTo(initialSystem, 0.02));
        return;
      }

      // 3. Set system brightness while override is active: updates system only.
      final appEventCountBefore = appEvents.length;
      expect(
        await rawChannel.invokeMethod('setSystemScreenBrightness', {
          'brightness': targetSys,
        }),
        isNull,
      );
      await Future<void>.delayed(const Duration(milliseconds: 100));
      expect(await screenBrightness.system, closeTo(targetSys, 0.02));
      expect(sysEvents.last, closeTo(targetSys, 0.02));
      expect(appEvents.length, appEventCountBefore);
      expect(await screenBrightness.application, closeTo(targetApp, 0.02));

      // 4. Reset application override: restores targetSys and emits on app stream.
      await screenBrightness.resetApplicationScreenBrightness();
      await Future<void>.delayed(const Duration(milliseconds: 100));
      expect(
        await screenBrightness.hasApplicationScreenBrightnessChanged,
        isFalse,
      );
      expect(await screenBrightness.application, closeTo(targetSys, 0.02));
      expect(appEvents.last, closeTo(targetSys, 0.02));

      // 5. Set system brightness with no override active: restores original
      //    brightness and emits system BEFORE application.
      eventOrder.clear();
      await screenBrightness.setSystemScreenBrightness(initialSystem);
      await Future<void>.delayed(const Duration(milliseconds: 100));
      expect(await screenBrightness.system, closeTo(initialSystem, 0.02));
      if (isLinux && initialSystem == 0.0) {
        expect(
          await screenBrightness.application,
          inInclusiveRange(0.0, minBrightnessUpperBound),
        );
      } else {
        expect(
          await screenBrightness.application,
          closeTo(initialSystem, 0.02),
        );
      }
      expect(eventOrder.length, greaterThanOrEqualTo(2));
      expect(eventOrder[0], startsWith('system:'));
      expect(eventOrder[1], startsWith('application:'));

      // 6. When auto-brightness is supported and writable (Android with
      //    WRITE_SETTINGS or GNOME Linux), toggle and restore it.
      final initialAuto = await screenBrightness.isAutoBrightness;
      if (initialAuto != null) {
        final autoEvents = <bool>[];
        final subAuto = screenBrightness.onAutoBrightnessChanged.listen(
          autoEvents.add,
        );
        try {
          try {
            await screenBrightness.setAutoBrightness(!initialAuto);
            await Future<void>.delayed(const Duration(milliseconds: 200));
            expect(await screenBrightness.isAutoBrightness, !initialAuto);
            expect(autoEvents, contains(!initialAuto));
          } on PlatformException catch (e) {
            // On Linux, GSettings keys can be locked by a dconf policy.
            if (!isLinux || e.code != '-1') {
              rethrow;
            }
          }
        } finally {
          try {
            await screenBrightness.setAutoBrightness(initialAuto);
          } catch (_) {}
          await subAuto.cancel();
        }
      }
    } finally {
      try {
        await screenBrightness.setAnimate(true);
      } catch (_) {}
      try {
        await screenBrightness.resetApplicationScreenBrightness();
      } catch (_) {}
      if (canChangeSystem) {
        try {
          await screenBrightness.setSystemScreenBrightness(initialSystem);
        } catch (_) {}
      }
      await subSys.cancel();
      await subApp.cancel();
    }
  }, skip: kIsWeb);
}
