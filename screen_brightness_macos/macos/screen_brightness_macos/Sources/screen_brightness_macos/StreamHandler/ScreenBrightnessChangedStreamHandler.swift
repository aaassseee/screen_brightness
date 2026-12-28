//
//  ScreenBrightnessChangeEventHandler.swift
//  screen_brightness
//
//  Created by Jack on 8/12/2021.
//

import Cocoa
import FlutterMacOS

public class ScreenBrightnessChangedStreamHandler: BaseStreamHandler {
    var onListenChanged: ((Bool) -> Void)?

    public override func onListen(withArguments arguments: Any?, eventSink events: @escaping FlutterEventSink) -> FlutterError? {
        let error = super.onListen(withArguments: arguments, eventSink: events)
        onListenChanged?(true)
        return error
    }

    public override func onCancel(withArguments arguments: Any?) -> FlutterError? {
        let error = super.onCancel(withArguments: arguments)
        onListenChanged?(false)
        return error
    }

    public func addScreenBrightnessToEventSink(_ screenBrightness: Float) {
        guard let eventSink = eventSink else {
            return
        }
        
        eventSink(Double(screenBrightness))
    }
}
