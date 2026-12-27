import Flutter
import UIKit

public class ScreenBrightnessIosPlugin: NSObject, FlutterPlugin, FlutterSceneLifeCycleDelegate {
    var registrar: FlutterPluginRegistrar
    var methodChannel: FlutterMethodChannel?

    var systemScreenBrightnessChangedEventChannel: FlutterEventChannel?
    let systemScreenBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler = ScreenBrightnessChangedStreamHandler()

    var applicationScreenBrightnessChangedEventChannel: FlutterEventChannel?
    let applicationScreenBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler = ScreenBrightnessChangedStreamHandler()
    
    var autoBrightnessChangedEventChannel: FlutterEventChannel?
    let autoBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler = ScreenBrightnessChangedStreamHandler()
    
    var systemScreenBrightness: CGFloat?
    var applicationScreenBrightness: CGFloat?
    private var pendingSystemScreenBrightnessRestoration: (target: CGFloat, id: UUID)?
    
    var isAutoReset: Bool = true
    var isAnimate: Bool = true
    private var isScenePaused: Bool = false
    
    private static let internalWriteNotificationGraceInterval: CFTimeInterval = 0.25

    // CADisplayLink-based brightness animation. It replaced the previous
    // Thread.sleep + OperationQueue implementation, which could stop short of the
    // target brightness because of the computed stride step.
    private var brightnessDisplayLink: CADisplayLink?
    private var brightnessAnimationStartTime: CFTimeInterval = 0
    private var brightnessAnimationDuration: TimeInterval = 0
    private var brightnessAnimationStartValue: CGFloat = 0
    private var brightnessAnimationTargetValue: CGFloat = 0
    private var brightnessAnimationRestorationID: UUID?
    private var suppressBrightnessNotificationUntil: CFTimeInterval = 0

    init(registrar: FlutterPluginRegistrar) {
        self.registrar = registrar
        super.init()
        systemScreenBrightness = clampBrightness(currentScreenBrightness)
        NotificationCenter.default.addObserver(
            self,
            selector: #selector(onSystemScreenBrightnessChanged),
            name: UIScreen.brightnessDidChangeNotification,
            object: nil
        )
    }

    deinit {
        NotificationCenter.default.removeObserver(self)
        brightnessDisplayLink?.invalidate()
    }

    public static func register(with registrar: FlutterPluginRegistrar) {
        let instance = ScreenBrightnessIosPlugin(registrar: registrar)
        instance.methodChannel = FlutterMethodChannel(name: "github.com/aaassseee/screen_brightness", binaryMessenger: registrar.messenger())
        registrar.addMethodCallDelegate(instance, channel: instance.methodChannel!)

        instance.systemScreenBrightnessChangedEventChannel = FlutterEventChannel(name: "github.com/aaassseee/screen_brightness/system_brightness_changed", binaryMessenger: registrar.messenger())
        instance.systemScreenBrightnessChangedEventChannel!.setStreamHandler(instance.systemScreenBrightnessChangedStreamHandler)

        instance.applicationScreenBrightnessChangedEventChannel = FlutterEventChannel(name: "github.com/aaassseee/screen_brightness/application_brightness_changed", binaryMessenger: registrar.messenger())
        instance.applicationScreenBrightnessChangedEventChannel!.setStreamHandler(instance.applicationScreenBrightnessChangedStreamHandler)

        // iOS cannot report the setting, the channel is registered anyway so the
        // Dart side can listen to it without a MissingPluginException.
        instance.autoBrightnessChangedEventChannel = FlutterEventChannel(name: "github.com/aaassseee/screen_brightness/auto_brightness_changed", binaryMessenger: registrar.messenger())
        instance.autoBrightnessChangedEventChannel!.setStreamHandler(instance.autoBrightnessChangedStreamHandler)
        
        registrar.addSceneDelegate(instance)
    }

    private var currentScreen: UIScreen? {
        return registrar.viewController?.view.window?.windowScene?.screen
    }

    var currentScreenBrightness: CGFloat {
        return currentScreen?.brightness ?? UIScreen.main.brightness
    }
    
    public func handle(_ call: FlutterMethodCall, result: @escaping FlutterResult) {
        switch call.method {
        case "getSystemScreenBrightness":
            handleGetSystemScreenBrightnessMethodCall(result: result)

        case "setSystemScreenBrightness":
            handleSetSystemScreenBrightnessMethodCall(call: call, result: result)

        case "getApplicationScreenBrightness":
            handleGetApplicationScreenBrightnessMethodCall(result: result)
            
        case "setApplicationScreenBrightness":
            handleSetApplicationScreenBrightnessMethodCall(call: call, result: result)
            
        case "resetApplicationScreenBrightness":
            handleResetApplicationScreenBrightnessMethodCall(result: result)
            
        case "hasApplicationScreenBrightnessChanged":
            handleHasApplicationScreenBrightnessChangedMethodCall(result: result)
            
        case "isAutoReset":
            handleIsAutoResetMethodCall(result: result)
            
        case "setAutoReset":
            handleSetAutoResetMethodCall(call: call, result: result)

        case "isAutoBrightness":
            handleIsAutoBrightnessMethodCall(result: result)

        case "setAutoBrightness":
            handleSetAutoBrightnessMethodCall(call: call, result: result)

        case "isAnimate":
            handleIsAnimateMethodCall(result: result)

        case "setAnimate":
            handleSetAnimateMethodCall(call: call, result: result)

        case "canChangeSystemBrightness":
            handleCanChangeSystemBrightnessMethodCall(result: result)

        default:
            result(FlutterMethodNotImplemented)
        }
    }

    private func handleGetSystemScreenBrightnessMethodCall(result: FlutterResult) {
        if applicationScreenBrightness == nil {
            if brightnessDisplayLink != nil,
               let target = pendingSystemScreenBrightnessRestoration?.target ?? systemScreenBrightness {
                result(target)
                return
            }
            let liveBrightness = systemBrightnessForApplicationOverrideStart()
            if systemScreenBrightness == nil {
                systemScreenBrightness = liveBrightness
            }
            result(liveBrightness)
            return
        }

        guard let systemScreenBrightness = systemScreenBrightness else {
            result(FlutterError.init(code: "-11", message: "Could not found system screen brightness value", details: nil))
            return
        }

        result(systemScreenBrightness)
    }

    private func handleSetSystemScreenBrightnessMethodCall(call: FlutterMethodCall, result: FlutterResult) {
        guard let parameters = call.arguments as? Dictionary<String, Any>,
              let brightness = parameters["brightness"] as? NSNumber,
              CFGetTypeID(brightness) != CFBooleanGetTypeID(),
              !brightness.doubleValue.isNaN else {
            result(FlutterError.init(code: "-2", message: "Unexpected error on null brightness", details: nil))
            return
        }

        let _brightness = CGFloat(brightness.doubleValue)
        let clampedBrightness = clampBrightness(_brightness)
        pendingSystemScreenBrightnessRestoration = nil
        systemScreenBrightness = clampedBrightness
        handleSystemScreenBrightnessChanged(clampedBrightness)
        if (applicationScreenBrightness == nil) {
            setScreenBrightness(targetBrightness: clampedBrightness, animated: isAnimate)
            handleApplicationScreenBrightnessChanged(clampedBrightness)
        }
        result(nil)
    }

    private func handleSystemScreenBrightnessChanged(_ brightness: CGFloat) {
        systemScreenBrightnessChangedStreamHandler.addScreenBrightnessToEventSink(brightness)
    }
    
    private func handleGetApplicationScreenBrightnessMethodCall(result: FlutterResult) {
        result(clampBrightness(currentScreenBrightness))
    }
    
    private func handleSetApplicationScreenBrightnessMethodCall(call: FlutterMethodCall, result: FlutterResult) {
        guard let parameters = call.arguments as? Dictionary<String, Any>,
              let brightness = parameters["brightness"] as? NSNumber,
              CFGetTypeID(brightness) != CFBooleanGetTypeID(),
              !brightness.doubleValue.isNaN else {
            result(FlutterError.init(code: "-2", message: "Unexpected error on null brightness", details: nil))
            return
        }
        
        // The system may have adjusted brightness while the app was active.
        // Capture it only before the first override, never from our own override.
        if applicationScreenBrightness == nil {
            systemScreenBrightness = systemBrightnessForApplicationOverrideStart()
        }

        let _brightness = CGFloat(brightness.doubleValue)
        let clampedBrightness = clampBrightness(_brightness)
        pendingSystemScreenBrightnessRestoration = nil
        setScreenBrightness(targetBrightness: clampedBrightness, animated: isAnimate)
        
        applicationScreenBrightness = clampedBrightness
        isScenePaused = false
        handleApplicationScreenBrightnessChanged(clampedBrightness)
        result(nil)
    }
    
    private func handleResetApplicationScreenBrightnessMethodCall(result: FlutterResult) {
        // With no override there is nothing to write. Preserve the stream event
        // so reset remains observable without restoring a potentially stale value.
        guard applicationScreenBrightness != nil else {
            handleApplicationScreenBrightnessChanged(systemBrightnessForApplicationOverrideStart())
            result(nil)
            return
        }

        guard let brightness = systemScreenBrightness else {
            result(FlutterError.init(code: "-2", message: "Unexpected error on null brightness", details: nil))
            return
        }
        
        recordSystemBrightnessRestoration(targetBrightness: brightness)
        setScreenBrightness(targetBrightness: brightness, animated: isAnimate)
        
        applicationScreenBrightness = nil
        handleApplicationScreenBrightnessChanged(brightness)
        result(nil)
    }

    private func handleApplicationScreenBrightnessChanged(_ brightness: CGFloat) {
        applicationScreenBrightnessChangedStreamHandler.addScreenBrightnessToEventSink(brightness)
    }

    private func handleHasApplicationScreenBrightnessChangedMethodCall(result: FlutterResult) {
        result(applicationScreenBrightness != nil)
    }
    
    private func handleIsAutoResetMethodCall(result: FlutterResult) {
        result(isAutoReset)
    }
    
    private func handleSetAutoResetMethodCall(call: FlutterMethodCall, result: FlutterResult) {
        guard let parameters = call.arguments as? Dictionary<String, Any>, let isAutoReset = parameters["isAutoReset"] as? Bool else {
            result(FlutterError.init(code: "-2", message: "Unexpected error on null isAutoReset", details: nil))
            return
        }
        
        self.isAutoReset = isAutoReset
        result(nil)
    }

    private func handleIsAutoBrightnessMethodCall(result: FlutterResult) {
        // iOS does not expose system adaptive brightness to apps; return nil to
        // indicate the setting is unknown/unsupported.
        result(nil)
    }

    private func handleSetAutoBrightnessMethodCall(call: FlutterMethodCall, result: FlutterResult) {
        guard let parameters = call.arguments as? Dictionary<String, Any>,
              parameters["isAutoBrightness"] as? Bool != nil else {
            result(FlutterError.init(code: "-2", message: "Unexpected error on null isAutoBrightness", details: nil))
            return
        }

        // Report the unsupported operation instead of pretending it was applied,
        // so callers can react to it.
        result(FlutterError.init(code: "-1", message: "Unable to change auto brightness mode", details: nil))
    }

    private func handleIsAnimateMethodCall(result: FlutterResult) {
        result(isAnimate)
    }

    private func handleSetAnimateMethodCall(call: FlutterMethodCall, result: FlutterResult) {
        guard let parameters = call.arguments as? Dictionary<String, Any>, let isAnimate = parameters["isAnimate"] as? Bool else {
            result(FlutterError.init(code: "-2", message: "Unexpected error on null isAnimate", details: nil))
            return
        }

        self.isAnimate = isAnimate
        result(nil)
    }

    private func handleCanChangeSystemBrightnessMethodCall(result: FlutterResult) {
        result(true)
    }
    
    public func sceneWillResignActive(_ scene: UIScene) {
        guard isAutoReset, !isScenePaused else {
            return
        }
        
        isScenePaused = true
        onApplicationPause()
    }
    
    public func sceneDidBecomeActive(_ scene: UIScene) {
        let wasPaused = isScenePaused
        isScenePaused = false

        if wasPaused {
            // This is intentionally refreshed even while an override exists: changes
            // made in the background become the baseline for the next lifecycle restore.
            // A quick reactivation during restoration must use its target, not a frame.
            syncSystemBrightness(systemBrightnessForApplicationOverrideStart())
            onApplicationResume()
        } else if applicationScreenBrightness == nil {
            // Even when isAutoReset is false (so the scene was not paused), sync
            // any external brightness change made while away when no override is active.
            syncSystemBrightness(systemBrightnessForApplicationOverrideStart())
        }
    }
    
    public func sceneDidEnterBackground(_ scene: UIScene) {
        // CADisplayLink stops ticking once the app is no longer visible, which
        // would leave a restore animation frozen at an intermediate brightness.
        // Jump straight to the animation target instead.
        guard brightnessDisplayLink != nil else {
            return
        }

        suppressBrightnessNotificationUntil = CACurrentMediaTime() + Self.internalWriteNotificationGraceInterval
        (currentScreen ?? UIScreen.main).brightness = brightnessAnimationTargetValue
        finishBrightnessAnimation()
    }

    public func sceneDidDisconnect(_ scene: UIScene) {
        isScenePaused = false
        onApplicationTerminate()
        pendingSystemScreenBrightnessRestoration = nil
    }
    
    public func detachFromEngine(for registrar: FlutterPluginRegistrar) {
        isScenePaused = false
        NotificationCenter.default.removeObserver(self)
        pendingSystemScreenBrightnessRestoration = nil

        // CADisplayLink retains its target, so it has to be invalidated when the
        // engine goes away.
        brightnessDisplayLink?.invalidate()
        brightnessDisplayLink = nil
        brightnessAnimationRestorationID = nil

        methodChannel?.setMethodCallHandler(nil)
        applicationScreenBrightnessChangedEventChannel?.setStreamHandler(nil)
        systemScreenBrightnessChangedEventChannel?.setStreamHandler(nil)
        autoBrightnessChangedEventChannel?.setStreamHandler(nil)
    }

    public func setScreenBrightness(targetBrightness: CGFloat, animated: Bool, duration: TimeInterval = 1.0) {
        // Stop any animation that is still running
        brightnessDisplayLink?.invalidate()
        brightnessDisplayLink = nil
        brightnessAnimationRestorationID = nil

        let restorationID = pendingSystemScreenBrightnessRestoration?.id
        let screen = currentScreen ?? UIScreen.main
        if !animated {
            pendingSystemScreenBrightnessRestoration = nil
            suppressBrightnessNotificationUntil = CACurrentMediaTime() + Self.internalWriteNotificationGraceInterval
            screen.brightness = clampBrightness(targetBrightness)
            return
        }

        // Prepare animation parameters
        brightnessAnimationStartValue = screen.brightness
        brightnessAnimationTargetValue = clampBrightness(targetBrightness)
        brightnessAnimationDuration = max(duration, 0.0001)
        brightnessAnimationStartTime = CACurrentMediaTime()
        brightnessAnimationRestorationID = restorationID

        // Use CADisplayLink on the main runloop for smooth per-frame updates
        brightnessDisplayLink = CADisplayLink(target: self, selector: #selector(handleBrightnessDisplayLink(_:)))
        brightnessDisplayLink?.add(to: .main, forMode: .common)
    }

    @objc private func handleBrightnessDisplayLink(_ link: CADisplayLink) {
        let elapsed = CACurrentMediaTime() - brightnessAnimationStartTime
        let progress = min(1.0, elapsed / brightnessAnimationDuration)
        let newBrightness = brightnessAnimationStartValue + CGFloat(progress) * (brightnessAnimationTargetValue - brightnessAnimationStartValue)
        (currentScreen ?? UIScreen.main).brightness = newBrightness

        if progress >= 1.0 {
            finishBrightnessAnimation()
        }
    }

    /// Stops the running animation and releases the restoration it owns.
    ///
    /// The animation target is not written here, callers that finish an animation
    /// early are responsible for applying `brightnessAnimationTargetValue`.
    private func finishBrightnessAnimation() {
        brightnessDisplayLink?.invalidate()
        brightnessDisplayLink = nil
        suppressBrightnessNotificationUntil = CACurrentMediaTime() + Self.internalWriteNotificationGraceInterval

        // Clear pending restoration only after the animation that owns it completes.
        if let restorationID = brightnessAnimationRestorationID,
           pendingSystemScreenBrightnessRestoration?.id == restorationID {
            pendingSystemScreenBrightnessRestoration = nil
        }
        brightnessAnimationRestorationID = nil
    }

    private func clampBrightness(_ brightness: CGFloat) -> CGFloat {
        return min(max(brightness, 0.0), 1.0)
    }

    private func syncSystemBrightness(_ currentSystemBrightness: CGFloat) {
        let clampedBrightness = clampBrightness(currentSystemBrightness)
        let changed = systemScreenBrightness.map { abs($0 - clampedBrightness) >= 0.001 } ?? true
        systemScreenBrightness = clampedBrightness
        guard changed else {
            return
        }
        handleSystemScreenBrightnessChanged(clampedBrightness)
        if applicationScreenBrightness == nil {
            handleApplicationScreenBrightnessChanged(clampedBrightness)
        }
    }
    
    @objc private func onSystemScreenBrightnessChanged(notification: Notification) {
        // Ignore notifications triggered by our own animations or writes, while
        // a restoration target is pending, or while focused with an active
        // application override (when the plugin owns hardware brightness).
        guard brightnessDisplayLink == nil,
              pendingSystemScreenBrightnessRestoration == nil,
              CACurrentMediaTime() >= suppressBrightnessNotificationUntil,
              isScenePaused || applicationScreenBrightness == nil,
              let screenObject = notification.object,
              let brightness = (screenObject as AnyObject).brightness else {
            return
        }

        if let activeScreen = currentScreen,
           let notifScreen = screenObject as? UIScreen,
           notifScreen !== activeScreen {
            return
        }

        syncSystemBrightness(brightness)
    }
    
    func onApplicationPause() {
        guard applicationScreenBrightness != nil,
              let systemScreenBrightness = systemScreenBrightness else {
            return
        }
        
        recordSystemBrightnessRestoration(targetBrightness: systemScreenBrightness)
        setScreenBrightness(targetBrightness: systemScreenBrightness, animated: isAnimate, duration: 0.5)
    }
    
    func onApplicationResume() {
        guard let applicationScreenBrightness = applicationScreenBrightness else {
            return
        }
        
        pendingSystemScreenBrightnessRestoration = nil
        setScreenBrightness(targetBrightness: applicationScreenBrightness, animated: isAnimate, duration: 0.5)
    }
    
    func onApplicationTerminate() {
        guard applicationScreenBrightness != nil,
              let systemScreenBrightness = systemScreenBrightness else {
            return
        }
        
        pendingSystemScreenBrightnessRestoration = nil
        setScreenBrightness(targetBrightness: systemScreenBrightness, animated: false)
    }

    private func recordSystemBrightnessRestoration(targetBrightness: CGFloat) {
        guard isAnimate else {
            pendingSystemScreenBrightnessRestoration = nil
            return
        }

        pendingSystemScreenBrightnessRestoration = (
            target: targetBrightness,
            id: UUID()
        )
    }

    private func systemBrightnessForApplicationOverrideStart() -> CGFloat {
        if let pending = pendingSystemScreenBrightnessRestoration {
            return pending.target
        }

        return clampBrightness(currentScreenBrightness)
    }
}
