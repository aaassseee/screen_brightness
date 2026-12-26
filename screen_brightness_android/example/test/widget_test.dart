import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:screen_brightness_android_example/main.dart';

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
}
