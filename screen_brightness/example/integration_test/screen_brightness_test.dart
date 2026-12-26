import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:integration_test/integration_test.dart';
import 'package:screen_brightness/screen_brightness.dart';

void main() {
  IntegrationTestWidgetsFlutterBinding.ensureInitialized();

  const rawChannel = MethodChannel('github.com/aaassseee/screen_brightness');
  final screenBrightness = ScreenBrightness.instance;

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
      '[INTEGRATION TEST] platform=$defaultTargetPlatform '
      'isAutoBrightness=$isAutoBrightness',
    );
    if (defaultTargetPlatform == TargetPlatform.windows ||
        defaultTargetPlatform == TargetPlatform.macOS ||
        defaultTargetPlatform == TargetPlatform.iOS) {
      expect(isAutoBrightness, isNull);
    }
    if (isAutoBrightness == null) {
      await expectPlatformError(
        () => screenBrightness.setAutoBrightness(true),
        code: '-1',
        message: 'Unable to change auto brightness mode',
      );
    }

    await expectLater(
      () => rawChannel.invokeMethod('nonExistentMethod'),
      throwsA(isA<MissingPluginException>()),
    );
  });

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
  });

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
  });

  testWidgets('live brightness read, write, override isolation, and reset', (
    tester,
  ) async {
    final canChangeSystem = await screenBrightness.canChangeSystemBrightness;
    final canChangeApp =
        canChangeSystem || defaultTargetPlatform == TargetPlatform.android;
    debugPrint(
      '[INTEGRATION TEST] platform=$defaultTargetPlatform '
      'canChangeSystemBrightness=$canChangeSystem '
      'canChangeApp=$canChangeApp',
    );

    // Reset with no active override must never fail with -2 on any platform.
    if (!canChangeApp) {
      await screenBrightness.resetApplicationScreenBrightness();
      expect(
        await screenBrightness.hasApplicationScreenBrightnessChanged,
        isFalse,
      );
      await expectPlatformError(
        () => screenBrightness.setSystemScreenBrightness(0.5),
        code: '-1',
        message: 'Unable to change system screen brightness',
      );
      return;
    }

    final initialSystem = await screenBrightness.system;
    final initialApp = await screenBrightness.application;
    debugPrint(
      '[INTEGRATION TEST] initial system=$initialSystem, application=$initialApp',
    );
    expect(initialSystem, inInclusiveRange(0.0, 1.0));
    expect(initialApp, inInclusiveRange(0.0, 1.0));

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
      final targetApp =
          (initialSystem >= 0.5 ? initialSystem - 0.10 : initialSystem + 0.10)
              .clamp(0.1, 0.9);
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
      // Linux floors raw sysfs/X11/logind writes at 1, so allow a small epsilon.
      expect(await screenBrightness.application, inInclusiveRange(0.0, 0.05));
      expect(appEvents.last, closeTo(0.0, 0.02));

      await screenBrightness.setApplicationScreenBrightness(targetApp);
      await Future<void>.delayed(const Duration(milliseconds: 100));

      if (!canChangeSystem) {
        // Reset restores back to initialSystem even without system-write perms.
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
      final targetSys =
          (initialSystem >= 0.5 ? initialSystem - 0.05 : initialSystem + 0.05)
              .clamp(0.1, 0.9);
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
      expect(await screenBrightness.application, closeTo(initialSystem, 0.02));
      expect(eventOrder.length, 2);
      expect(eventOrder[0], startsWith('system:'));
      expect(eventOrder[1], startsWith('application:'));

      // 6. When auto-brightness is supported and writable, toggle and restore.
      final initialAuto = await screenBrightness.isAutoBrightness;
      if (initialAuto != null) {
        final autoEvents = <bool>[];
        final subAuto = screenBrightness.onAutoBrightnessChanged.listen(
          autoEvents.add,
        );
        try {
          await screenBrightness.setAutoBrightness(!initialAuto);
          await Future<void>.delayed(const Duration(milliseconds: 200));
          expect(await screenBrightness.isAutoBrightness, !initialAuto);
          expect(autoEvents, contains(!initialAuto));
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
  });
}
