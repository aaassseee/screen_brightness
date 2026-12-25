// This is a basic Flutter widget test.
//
// To perform an interaction with a widget in your test, use the WidgetTester
// utility in the flutter_test package. For example, you can send tap and scroll
// gestures. You can also use WidgetTester to find child widgets in the widget
// tree, read text, and verify that the values of widget properties are correct.

import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';

import 'package:screen_brightness_linux_example/main.dart';

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();

  const methodChannel = MethodChannel('github.com/aaassseee/screen_brightness');
  const systemChannel = MethodChannel(
    'github.com/aaassseee/screen_brightness/system_brightness_changed',
  );
  const applicationChannel = MethodChannel(
    'github.com/aaassseee/screen_brightness/application_brightness_changed',
  );
  const autoChannel = MethodChannel(
    'github.com/aaassseee/screen_brightness/auto_brightness_changed',
  );

  final messenger =
      TestDefaultBinaryMessengerBinding.instance.defaultBinaryMessenger;

  setUp(() {
    messenger.setMockMethodCallHandler(methodChannel, (call) async {
      switch (call.method) {
        case 'getSystemScreenBrightness':
        case 'getApplicationScreenBrightness':
          return 0.5;
        case 'hasApplicationScreenBrightnessChanged':
          return false;
        case 'isAutoReset':
        case 'isAnimate':
          return true;
        case 'canChangeSystemBrightness':
          return true;
        case 'isAutoBrightness':
          return null;
        default:
          return null;
      }
    });
    for (final channel in [systemChannel, applicationChannel, autoChannel]) {
      messenger.setMockMethodCallHandler(channel, (call) async => null);
    }
  });

  tearDown(() {
    messenger.setMockMethodCallHandler(methodChannel, null);
    for (final channel in [systemChannel, applicationChannel, autoChannel]) {
      messenger.setMockMethodCallHandler(channel, null);
    }
  });

  testWidgets('renders the example home page', (WidgetTester tester) async {
    await tester.pumpWidget(const MyApp());
    await tester.pump();

    expect(find.text('Screen brightness example'), findsOneWidget);
  });

  testWidgets(
    'reports auto brightness as unsupported when the platform returns null',
    (WidgetTester tester) async {
      await tester.pumpWidget(const MyApp());
      await tester.pump();

      await tester.tap(find.text('Setting page'));
      await tester.pumpAndSettle();

      expect(find.text('Auto Brightness'), findsOneWidget);
      expect(find.text('Not supported on this platform'), findsOneWidget);
      expect(find.text('Can change system brightness'), findsOneWidget);
    },
  );
}
