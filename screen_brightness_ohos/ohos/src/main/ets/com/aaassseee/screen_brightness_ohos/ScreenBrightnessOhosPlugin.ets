import {
  AbilityAware,
  FlutterPlugin,
  FlutterPluginBinding,
  MethodCall,
  MethodChannel,
  MethodResult,
  AbilityPluginBinding,
  MethodCallHandler,
  FlutterManager,
  Log,
  EventChannel
} from "@ohos/flutter_ohos";
import settings from '@ohos.settings';
import { window } from "@kit.ArkUI";
import ScreenBrightnessChangedStreamHandler from "./stream_handler/ScreenBrightnessChangedStreamHandler";

const TAG = "ScreenBrightnessOhosPlugin"

export default class ScreenBrightnessOhosPlugin implements FlutterPlugin, MethodCallHandler, AbilityAware {
  private pluginBinding: FlutterPluginBinding | null = null;
  private methodChannel?: MethodChannel;
  private systemScreenBrightness?: number;
  private applicationScreenBrightness?: number;
  private abilityPluginBinding: AbilityPluginBinding | null = null;
  private mainWindow: window.Window | null = null;
  private systemScreenBrightnessChangedEventChannel?: EventChannel;
  private systemScreenBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler | null = null;
  private applicationScreenBrightnessChangedEventChannel?: EventChannel;
  private applicationScreenBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler | null = null;
  private autoBrightnessChangedEventChannel?: EventChannel;
  private autoBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler | null = null;
  private isAutoReset: boolean = true;
  private isAnimate: boolean = true;

  onMethodCall(call: MethodCall, result: MethodResult): void {
    if (!this.mainWindow) {
      this.getWindow();
    }
    switch (call.method) {
      case "getSystemScreenBrightness":
        this.handleGetSystemScreenBrightnessMethodCall(result);
        break;
      case "setSystemScreenBrightness":
        this.handleSetSystemScreenBrightnessMethodCall(call, result);
        break;
      case "getApplicationScreenBrightness":
        this.handleGetApplicationScreenBrightnessMethodCall(result);
        break;
      case "setApplicationScreenBrightness":
        this.handleSetApplicationScreenBrightnessMethodCall(call, result);
        break;
      case "resetApplicationScreenBrightness":
        this.handleResetApplicationScreenBrightnessMethodCall(result);
        break;
      case "hasApplicationScreenBrightnessChanged":
        this.handleHasApplicationScreenBrightnessChangedMethodCall(result);
        break;
      case "isAutoReset":
        this.handleIsAutoResetMethodCall(result);
        break;
      case "setAutoReset":
        this.handleSetAutoResetMethodCall(call, result);
        break;
      case "isAnimate":
        this.handleIsAnimateMethodCall(result);
        break;
      case "setAnimate":
        this.handleSetAnimateMethodCall(call, result);
        break;
      case "isAutoBrightness":
        this.handleIsAutoBrightnessMethodCall(result);
        break;
      case "setAutoBrightness":
        this.handleSetAutoBrightnessMethodCall(call, result);
        break;
      case "canChangeSystemBrightness":
        this.handleCanChangeSystemBrightness(result);
        break;
      default:
        result.notImplemented(); break;
    }
  }

  getUniqueClassName(): string {
    return TAG;
  }

  onAttachedToEngine(binding: FlutterPluginBinding): void {
    this.pluginBinding = binding;
    this.methodChannel = new MethodChannel(binding.getBinaryMessenger(), "github.com/aaassseee/screen_brightness");
    this.methodChannel.setMethodCallHandler(this);

    this.applicationScreenBrightnessChangedEventChannel = new EventChannel(binding.getBinaryMessenger(),
      "github.com/aaassseee/screen_brightness/application_brightness_changed");

    this.systemScreenBrightnessChangedEventChannel = new EventChannel(binding.getBinaryMessenger(),
      "github.com/aaassseee/screen_brightness/system_brightness_changed");

    this.autoBrightnessChangedEventChannel = new EventChannel(binding.getBinaryMessenger(),
      "github.com/aaassseee/screen_brightness/auto_brightness_changed");

    try {
      this.systemScreenBrightness = this.getSystemScreenBrightness();
    } catch (e) {
      Log.e(TAG, e);
    }

    this.systemScreenBrightnessChangedStreamHandler = new ScreenBrightnessChangedStreamHandler(null);
    this.systemScreenBrightnessChangedEventChannel.setStreamHandler(this.systemScreenBrightnessChangedStreamHandler);

    this.applicationScreenBrightnessChangedStreamHandler = new ScreenBrightnessChangedStreamHandler(null);
    this.applicationScreenBrightnessChangedEventChannel.setStreamHandler(this.applicationScreenBrightnessChangedStreamHandler);

    // OHOS cannot report the setting, the channel is registered anyway so the
    // Dart side can listen to it without a MissingPluginException.
    this.autoBrightnessChangedStreamHandler = new ScreenBrightnessChangedStreamHandler(null);
    this.autoBrightnessChangedEventChannel?.setStreamHandler(this.autoBrightnessChangedStreamHandler);
  }

  onAttachedToAbility(binding: AbilityPluginBinding): void {
    this.abilityPluginBinding = binding;
    this.getWindow();
    if (this.mainWindow && this.applicationScreenBrightness != undefined) {
      try {
        this.mainWindow.setWindowBrightness(this.applicationScreenBrightness);
      } catch (e) {
        Log.e(TAG, e);
      }
    }
  }

  onDetachedFromAbility(): void {
    this.abilityPluginBinding = null;
    this.mainWindow = null;
  }

  onDetachedFromEngine(binding: FlutterPluginBinding): void {
    this.pluginBinding = null;
    this.methodChannel?.setMethodCallHandler(null);
    this.systemScreenBrightnessChangedEventChannel?.setStreamHandler(null);
    this.systemScreenBrightnessChangedStreamHandler = null;
    this.applicationScreenBrightnessChangedEventChannel?.setStreamHandler(null);
    this.applicationScreenBrightnessChangedStreamHandler = null;
    this.autoBrightnessChangedEventChannel?.setStreamHandler(null);
    this.autoBrightnessChangedStreamHandler = null;
  }

  private getWindow(): void {
    const abilityContext = this.abilityPluginBinding?.getAbility().context;
    if (!abilityContext) {
      return;
    }
    try {
      const uiAbility = FlutterManager.getInstance().getUIAbility(abilityContext);
      const windowStage = FlutterManager.getInstance().getWindowStage(uiAbility);
      this.mainWindow = windowStage?.getMainWindowSync() ?? null;
    } catch (e) {
      Log.e(TAG, e);
      this.mainWindow = null;
    }
  }

  private getSystemScreenBrightness(): number {
    const appContext = this.pluginBinding?.getApplicationContext();
    if (!appContext) {
      throw new Error("Application context is unavailable");
    }
    let value = settings.getValueSync(
      appContext,
      settings.display.SCREEN_BRIGHTNESS_STATUS,
      '100',
    );
    const parsed = parseFloat(value) / 255;
    if (isNaN(parsed)) {
      throw new Error(`Invalid system brightness value: ${value}`);
    }
    return Math.min(Math.max(parsed, 0), 1);
  }

  private handleGetSystemScreenBrightnessMethodCall(result: MethodResult): void {
    try {
      this.systemScreenBrightness = this.getSystemScreenBrightness();
    } catch (e) {
      Log.e(TAG, e);
    }
    if (this.systemScreenBrightness == undefined) {
      result.error("-11", "Could not found system screen brightness value", null);
      return;
    }
    result.success(this.systemScreenBrightness);
  }

  private handleSetSystemScreenBrightnessMethodCall(call: MethodCall, result: MethodResult) {
    let brightness: number | null | undefined = call.argument("brightness");
    if (typeof brightness !== "number" || isNaN(brightness)) {
      result.error("-2", "Unexpected error on null brightness", null);
      return;
    }
    result.error("-1", "Unable to change system screen brightness", null);
  }

  private handleGetApplicationScreenBrightnessMethodCall(result: MethodResult): void {
    if (!this.mainWindow) {
      result.error("-10", "Unexpected error on ability binding", null);
      return;
    }
    try {
      const windowBrightness = this.mainWindow.getWindowProperties().brightness;
      if (windowBrightness != undefined && !isNaN(windowBrightness) && windowBrightness >= 0) {
        result.success(Math.min(Math.max(windowBrightness, 0), 1));
        return;
      }
    } catch (e) {
      Log.e(TAG, e);
    }

    try {
      const brightness = this.getSystemScreenBrightness();
      this.systemScreenBrightness = brightness;
      result.success(brightness);
    } catch (e) {
      result.error("-11", "Could not found application screen brightness", null);
    }
  }

  private handleSetApplicationScreenBrightnessMethodCall(call: MethodCall, result: MethodResult): void {
    if (!this.mainWindow) {
      result.error("-10", "Unexpected error on ability binding", null);
      return;
    }
    let brightness: number | null | undefined = call.argument("brightness");
    if (typeof brightness !== "number" || isNaN(brightness)) {
      result.error("-2", "Unexpected error on null brightness", null);
      return;
    }
    const target = Math.min(Math.max(brightness, 0), 1);
    try {
      this.mainWindow.setWindowBrightness(target);
      this.applicationScreenBrightness = target;
      this.handleApplicationScreenBrightnessChanged(target);
      result.success(null);
    } catch (e) {
      result.error("-1", "Unable to change application screen brightness", null);
    }
  }

  private handleResetApplicationScreenBrightnessMethodCall(result: MethodResult): void {
    if (!this.mainWindow) {
      result.error("-10", "Unexpected error on ability binding", null);
      return;
    }
    if (this.applicationScreenBrightness != undefined) {
      try {
        this.mainWindow.setWindowBrightness(-1);
        this.applicationScreenBrightness = undefined;
      } catch (e) {
        result.error("-1", "Unable to reset application screen brightness", null);
        return;
      }
    }
    try {
      this.systemScreenBrightness = this.getSystemScreenBrightness();
    } catch (e) {
      Log.e(TAG, e);
    }
    if (this.systemScreenBrightness != undefined) {
      this.handleApplicationScreenBrightnessChanged(this.systemScreenBrightness);
    }
    result.success(null);
  }

  private handleApplicationScreenBrightnessChanged(brightness: number) {
    this.applicationScreenBrightnessChangedStreamHandler?.addScreenBrightnessToEventSink(brightness);
  }

  private handleHasApplicationScreenBrightnessChangedMethodCall(result: MethodResult) {
    result.success(this.applicationScreenBrightness != null);
  }

  private handleIsAutoResetMethodCall(result: MethodResult) {
    result.success(this.isAutoReset)
  }

  private handleSetAutoResetMethodCall(call: MethodCall, result: MethodResult) {
    let isAutoReset: boolean | null | undefined = call.argument("isAutoReset");
    if (typeof isAutoReset !== "boolean") {
      result.error("-2", "Unexpected error on null isAutoReset", null);
      return;
    }

    this.isAutoReset = isAutoReset;
    result.success(null);
  }

  private handleIsAnimateMethodCall(result: MethodResult) {
    result.success(this.isAnimate);
  }

  private handleSetAnimateMethodCall(call: MethodCall, result: MethodResult) {
    let isAnimate: boolean | null | undefined = call.argument("isAnimate");
    if (typeof isAnimate !== "boolean") {
      result.error("-2", "Unexpected error on null isAnimate", null);
      return;
    }

    this.isAnimate = isAnimate;
    result.success(null);
  }

  private handleCanChangeSystemBrightness(result: MethodResult): void {
    result.success(false);
  }

  private handleIsAutoBrightnessMethodCall(result: MethodResult): void {
    // OHOS does not expose an API for automatic/adaptive brightness in this plugin.
    // Return null to indicate unknown/unsupported.
    result.success(null);
  }

  private handleSetAutoBrightnessMethodCall(call: MethodCall, result: MethodResult): void {
    let isAutoBrightness: boolean | null | undefined = call.argument("isAutoBrightness");
    if (typeof isAutoBrightness !== "boolean") {
      result.error("-2", "Unexpected error on null isAutoBrightness", null);
      return;
    }

    // OHOS does not expose an API for automatic/adaptive brightness in this plugin.
    // Report the unsupported operation instead of pretending it was applied.
    result.error("-1", "Unable to change auto brightness mode", null);
  }
}
