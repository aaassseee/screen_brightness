#ifndef FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_WINDOWS_PLUGIN_H_
#define FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_WINDOWS_PLUGIN_H_

// This must be included before many other Windows headers.
#include <Windows.h>

#include <flutter/method_channel.h>
#include <flutter/event_channel.h>
#include <flutter/event_stream_handler_functions.h>
#include <flutter/plugin_registrar_windows.h>
#include <flutter/standard_method_codec.h>

#include <map>
#include <memory>
#include <sstream>
#include <highlevelmonitorconfigurationapi.h>

#include "screen_brightness_changed_stream_handler.h"

namespace screen_brightness
{
	class ScreenBrightnessWindowsPlugin final : public flutter::Plugin
	{
	public:
		static void RegisterWithRegistrar(flutter::PluginRegistrarWindows* registrar);

		ScreenBrightnessWindowsPlugin(flutter::PluginRegistrarWindows* registrar);

		virtual ~ScreenBrightnessWindowsPlugin();

	private:
		flutter::PluginRegistrarWindows* registrar_;

		HWND window_handler_ = nullptr;

		HMONITOR current_monitor_ = nullptr;

		int window_proc_id_ = -1;

		ScreenBrightnessChangedStreamHandler* system_screen_brightness_changed_stream_handler_ = nullptr;

		ScreenBrightnessChangedStreamHandler* application_screen_brightness_changed_stream_handler_ = nullptr;

		ScreenBrightnessChangedStreamHandler* auto_brightness_changed_stream_handler_ = nullptr;

		long minimum_screen_brightness_ = -1;

		long maximum_screen_brightness_ = -1;

		double system_screen_brightness_ = -1.0;

		double application_screen_brightness_ = -1.0;

		bool is_auto_reset_ = true;

		bool is_animate_ = true;

		bool is_paused_ = false;

		// Called when a method is called on this plugin's channel from Dart.
		void HandleMethodCall(const flutter::MethodCall<flutter::EncodableValue>& method_call,
			std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleGetSystemScreenBrightnessMethodCall(std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleSetSystemScreenBrightnessMethodCall(
			const flutter::MethodCall<flutter::EncodableValue>& call,
			std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleSystemScreenBrightnessChanged(double brightness);

		void HandleGetApplicationScreenBrightnessMethodCall(std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleSetApplicationScreenBrightnessMethodCall(
			const flutter::MethodCall<flutter::EncodableValue>& call,
			std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleResetApplicationScreenBrightnessMethodCall(std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleApplicationScreenBrightnessChanged(double brightness);

		void HandleHasApplicationScreenBrightnessChangedMethodCall(std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result) const;

		void HandleIsAutoResetMethodCall(std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleSetAutoResetMethodCall(const flutter::MethodCall<flutter::EncodableValue>& call,
			std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleIsAutoBrightnessMethodCall(std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleSetAutoBrightnessMethodCall(const flutter::MethodCall<flutter::EncodableValue>& call,
			std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleIsAnimateMethodCall(std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleSetAnimateMethodCall(const flutter::MethodCall<flutter::EncodableValue>& call,
			std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		void HandleCanChangeSystemBrightnessMethodCall(std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

		// Returns the arguments of |call| as an encodable map, or nullptr when the
		// call carries no arguments or they are not a map. Never throws, unlike
		// dereferencing arguments() directly.
		[[nodiscard]] static const flutter::EncodableMap* ArgumentsOf(
			const flutter::MethodCall<flutter::EncodableValue>& call);

		// Returns the value stored under |key| in |call|, or nullptr when the call
		// has no such argument. Never throws, unlike `arguments().at(key)`.
		[[nodiscard]] static const flutter::EncodableValue* ArgumentOf(
			const flutter::MethodCall<flutter::EncodableValue>& call, const char* key);

		std::optional<LRESULT> HandleWindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

		void GetScreenBrightness(long& minimum_screen_brightness, long& screen_brightness, long& maximum_screen_brightness);

		void SetScreenBrightness(long screen_brightness);

		[[nodiscard]] bool HasValidBrightnessRange() const;

		bool EnsureBrightnessRange();

		[[nodiscard]] double GetScreenBrightnessPercentage(long screen_brightness) const;

		[[nodiscard]] long GetScreenBrightnessValueByPercentage(double percentage) const;

		void OnApplicationPause();

		void OnApplicationResume();
	};
}

#endif  // FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_WINDOWS_PLUGIN_H_
