import Cocoa
import FlutterMacOS

enum ScreenBrightnessError: Error {
    case serviceMissing
}

public class ScreenBrightnessMacosPlugin: NSObject, FlutterPlugin {
    var methodChannel: FlutterMethodChannel?
    
    var systemScreenBrightnessChangedEventChannel: FlutterEventChannel?
    let systemScreenBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler = ScreenBrightnessChangedStreamHandler()
    
    var applicationScreenBrightnessChangedEventChannel: FlutterEventChannel?
    let applicationScreenBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler = ScreenBrightnessChangedStreamHandler()
    
    var autoBrightnessChangedEventChannel: FlutterEventChannel?
    let autoBrightnessChangedStreamHandler: ScreenBrightnessChangedStreamHandler = ScreenBrightnessChangedStreamHandler()
    
    var systemScreenBrightness: Float?
    var applicationScreenBrightness: Float?
    
    var isAutoReset: Bool = true
    var isAnimate: Bool = true
    var isPaused: Bool = false
    private var isSystemBrightnessStreamListening: Bool = false
    private var isApplicationBrightnessStreamListening: Bool = false
    
    var brightnessPollingTimer: Timer?
    
    public static func register(with registrar: FlutterPluginRegistrar) {
        let instance = ScreenBrightnessMacosPlugin()
        instance.methodChannel = FlutterMethodChannel(name: "github.com/aaassseee/screen_brightness", binaryMessenger: registrar.messenger)
        registrar.addMethodCallDelegate(instance, channel: instance.methodChannel!)

        instance.systemScreenBrightnessChangedEventChannel = FlutterEventChannel(name: "github.com/aaassseee/screen_brightness/system_brightness_changed", binaryMessenger: registrar.messenger)
        instance.systemScreenBrightnessChangedEventChannel!.setStreamHandler(instance.systemScreenBrightnessChangedStreamHandler)

        instance.applicationScreenBrightnessChangedEventChannel = FlutterEventChannel(name: "github.com/aaassseee/screen_brightness/application_brightness_changed", binaryMessenger: registrar.messenger)
        instance.applicationScreenBrightnessChangedEventChannel!.setStreamHandler(instance.applicationScreenBrightnessChangedStreamHandler)

        // macOS cannot report the setting, the channel is registered anyway so the
        // Dart side can listen to it without a MissingPluginException.
        instance.autoBrightnessChangedEventChannel = FlutterEventChannel(name: "github.com/aaassseee/screen_brightness/auto_brightness_changed", binaryMessenger: registrar.messenger)
        instance.autoBrightnessChangedEventChannel!.setStreamHandler(instance.autoBrightnessChangedStreamHandler)
    }
    
    override init() {
        super.init()
        systemScreenBrightness = try? getScreenBrightness()

        systemScreenBrightnessChangedStreamHandler.onListenChanged = { [weak self] isListening in
            guard let self = self else {
                return
            }
            self.isSystemBrightnessStreamListening = isListening
            self.updateBrightnessPollingTimer()
        }

        applicationScreenBrightnessChangedStreamHandler.onListenChanged = { [weak self] isListening in
            guard let self = self else {
                return
            }
            self.isApplicationBrightnessStreamListening = isListening
            self.updateBrightnessPollingTimer()
        }
        
        NotificationCenter.default.addObserver(self, selector: #selector(applicationWillResignActive), name: NSApplication.willResignActiveNotification, object: nil)
        
        NotificationCenter.default.addObserver(self, selector: #selector(applicationDidBecomeActive), name: NSApplication.didBecomeActiveNotification, object: nil)
        
        NotificationCenter.default.addObserver(self, selector: #selector(applicationWillTerminate), name: NSApplication.willTerminateNotification, object: nil)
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
        if systemScreenBrightness == nil, applicationScreenBrightness == nil,
           let current = try? getScreenBrightness() {
            systemScreenBrightness = current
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

        let _brightness = Float(brightness.doubleValue)
        let clampedBrightness = clampBrightness(_brightness)
        do {
            if applicationScreenBrightness == nil {
                try setScreenBrightness(targetBrightness: clampedBrightness)
            }
            systemScreenBrightness = clampedBrightness
            handleSystemScreenBrightnessChanged(clampedBrightness)
            if applicationScreenBrightness == nil {
                handleApplicationScreenBrightnessChanged(clampedBrightness)
            }
            result(nil)
        } catch {
            result(FlutterError.init(code: "-1", message: "Unable to change system screen brightness", details: nil))
        }
    }
    
    private func handleSystemScreenBrightnessChanged(_ brightness: Float) {
        systemScreenBrightnessChangedStreamHandler.addScreenBrightnessToEventSink(brightness)
    }
    
    private func handleGetApplicationScreenBrightnessMethodCall(result: FlutterResult) {
        do {
            let _brightness = try getScreenBrightness()
            result(_brightness)
        } catch {
            result(FlutterError.init(code: "-11", message: "Could not found application screen brightness", details: nil))
        }
    }
    
    private func handleSetApplicationScreenBrightnessMethodCall(call: FlutterMethodCall, result: FlutterResult) {
        guard let parameters = call.arguments as? Dictionary<String, Any>,
              let brightness = parameters["brightness"] as? NSNumber,
              CFGetTypeID(brightness) != CFBooleanGetTypeID(),
              !brightness.doubleValue.isNaN else {
            result(FlutterError.init(code: "-2", message: "Unexpected error on null brightness", details: nil))
            return
        }
        
        // Capture the current hardware brightness before applying the first
        // override so external changes made while focused are not lost on reset.
        if applicationScreenBrightness == nil, let currentSystemBrightness = try? getScreenBrightness() {
            systemScreenBrightness = currentSystemBrightness
        }

        let _brightness = Float(brightness.doubleValue)
        let clampedBrightness = clampBrightness(_brightness)
        do {
            try setScreenBrightness(targetBrightness: clampedBrightness)
            applicationScreenBrightness = clampedBrightness
            isPaused = false
            updateBrightnessPollingTimer()
            handleApplicationScreenBrightnessChanged(clampedBrightness)
            result(nil)
        } catch {
            result(FlutterError.init(code: "-1", message: "Unable to change application screen brightness", details: nil))
        }
    }
    
    private func handleResetApplicationScreenBrightnessMethodCall(result: FlutterResult) {
        guard applicationScreenBrightness != nil else {
            if let currentBrightness = (try? getScreenBrightness()) ?? systemScreenBrightness {
                handleApplicationScreenBrightnessChanged(currentBrightness)
            }
            result(nil)
            return
        }

        guard let brightness = systemScreenBrightness else {
            result(FlutterError.init(code: "-2", message: "Unexpected error on null brightness", details: nil))
            return
        }
        
        do {
            try setScreenBrightness(targetBrightness: brightness)
            applicationScreenBrightness = nil
            handleApplicationScreenBrightnessChanged(brightness)
            result(nil)
        } catch {
            result(FlutterError.init(code: "-1", message: "Unable to reset application screen brightness", details: nil))
        }
    }
    
    private func handleApplicationScreenBrightnessChanged(_ brightness: Float) {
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
        // macOS does not expose an automatic brightness toggle through a public API
        // in this plugin, so return nil to indicate the setting is unknown.
        result(nil)
    }

    private func handleSetAutoBrightnessMethodCall(call: FlutterMethodCall, result: FlutterResult) {
        guard let parameters = call.arguments as? Dictionary<String, Any>,
              parameters["isAutoBrightness"] as? Bool != nil else {
            result(FlutterError.init(code: "-2", message: "Unexpected error on null isAutoBrightness", details: nil))
            return
        }

        // macOS does not expose an automatic brightness toggle through a public API
        // in this plugin, report the unsupported operation instead of pretending it
        // was applied.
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
        result((try? getScreenBrightness()) != nil)
    }
    
    @objc public func applicationWillResignActive(notification: Notification) {
        guard isAutoReset else {
            return
        }
        
        onApplicationPause()
        updateBrightnessPollingTimer()
    }
    
    @objc public func applicationDidBecomeActive(notification: Notification) {
        guard isAutoReset else {
            return
        }
        
        guard isPaused else {
            updateBrightnessPollingTimer()
            return
        }
        isPaused = false
        updateBrightnessPollingTimer()
        
        if let _systemScreenBrightness = try? getScreenBrightness() {
            systemScreenBrightness = _systemScreenBrightness
            handleSystemScreenBrightnessChanged(_systemScreenBrightness)
            if (applicationScreenBrightness == nil) {
                handleApplicationScreenBrightnessChanged(_systemScreenBrightness)
            }
        }
        
        onApplicationResume()
    }
    
    @objc public func applicationWillTerminate(notification: Notification) {
        onApplicationPause()
        NotificationCenter.default.removeObserver(self)
        
        brightnessPollingTimer?.invalidate()
        brightnessPollingTimer = nil
    }
    
    deinit {
        onApplicationPause()
        NotificationCenter.default.removeObserver(self)
        brightnessPollingTimer?.invalidate()
        brightnessPollingTimer = nil
        
        methodChannel?.setMethodCallHandler(nil)
        applicationScreenBrightnessChangedEventChannel?.setStreamHandler(nil)
        systemScreenBrightnessChangedEventChannel?.setStreamHandler(nil)
        autoBrightnessChangedEventChannel?.setStreamHandler(nil)
    }
    
    @discardableResult private func getIODisplayConnectServices(iterator: inout io_iterator_t) throws -> kern_return_t {
        var port: mach_port_t = kIOMasterPortDefault
        if #available(macOS 12.0, *) {
            port = kIOMainPortDefault
        }
        
        let result = IOServiceGetMatchingServices(port, IOServiceMatching("IODisplayConnect"), &iterator)
        
        guard result == kIOReturnSuccess else {
            throw ScreenBrightnessError.serviceMissing
        }
        
        return result
    }
    
    private func getScreenBrightness() throws -> Float {
        var brightness: Float = 0.0
        var iterator: io_iterator_t = 0
        try getIODisplayConnectServices(iterator: &iterator)
        defer { IOObjectRelease(iterator) }
        
        var foundService = false
        var service = IOIteratorNext(iterator)
        while service != 0 {
            var serviceBrightness: Float = 0.0
            if IODisplayGetFloatParameter(service, 0, kIODisplayBrightnessKey as CFString, &serviceBrightness) == kIOReturnSuccess {
                brightness = serviceBrightness
                foundService = true
            }
            IOObjectRelease(service)
            service = IOIteratorNext(iterator)
        }
        
        guard foundService else {
            throw ScreenBrightnessError.serviceMissing
        }
        
        return clampBrightness(brightness)
    }
    
    private func setScreenBrightness(targetBrightness: Float) throws {
        var iterator: io_iterator_t = 0
        try getIODisplayConnectServices(iterator: &iterator)
        defer { IOObjectRelease(iterator) }
        
        var foundService = false
        var service = IOIteratorNext(iterator)
        while service != 0 {
            if IODisplaySetFloatParameter(service, 0, kIODisplayBrightnessKey as CFString, targetBrightness) == kIOReturnSuccess {
                foundService = true
            }
            IOObjectRelease(service)
            service = IOIteratorNext(iterator)
        }

        guard foundService else {
            throw ScreenBrightnessError.serviceMissing
        }
    }

    private func clampBrightness(_ brightness: Float) -> Float {
        return min(max(brightness, 0.0), 1.0)
    }

    private func updateBrightnessPollingTimer() {
        let shouldPoll = isPaused || isSystemBrightnessStreamListening || isApplicationBrightnessStreamListening
        if shouldPoll {
            if brightnessPollingTimer == nil {
                brightnessPollingTimer = Timer.scheduledTimer(withTimeInterval: 1, repeats: true) { [weak self] _ in
                    self?.pollSystemBrightness()
                }
            }
        } else {
            brightnessPollingTimer?.invalidate()
            brightnessPollingTimer = nil
        }
    }

    private func pollSystemBrightness() {
        guard isPaused || applicationScreenBrightness == nil,
              let brightness = try? getScreenBrightness() else {
            return
        }

        if let previous = systemScreenBrightness, abs(previous - brightness) < 0.001 {
            return
        }

        systemScreenBrightness = brightness
        handleSystemScreenBrightnessChanged(brightness)
        if applicationScreenBrightness == nil {
            handleApplicationScreenBrightnessChanged(brightness)
        }
    }

    func onApplicationPause() {
        guard !isPaused else {
            return
        }

        if applicationScreenBrightness != nil, let systemScreenBrightness = systemScreenBrightness {
            do {
                try setScreenBrightness(targetBrightness: systemScreenBrightness)
            } catch {
                return
            }
        }

        isPaused = true
    }

    func onApplicationResume() {
        guard let applicationScreenBrightness = applicationScreenBrightness else {
            return
        }

        try? setScreenBrightness(targetBrightness: applicationScreenBrightness)
    }
}
