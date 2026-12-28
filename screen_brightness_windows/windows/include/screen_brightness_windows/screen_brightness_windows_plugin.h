#ifndef FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_WINDOWS_PLUGIN_H_
#define FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_WINDOWS_PLUGIN_H_

// This must be included before many other Windows headers.
#include <Windows.h>

#include <flutter/method_channel.h>
#include <flutter/event_channel.h>
#include <flutter/event_stream_handler_functions.h>
#include <flutter/plugin_registrar_windows.h>
#include <flutter/standard_method_codec.h>

#include <chrono>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>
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

		HWND ui_top_level_window_ = nullptr;

		HMONITOR current_monitor_ = nullptr;

		int window_proc_id_ = -1;

		UINT brightness_polled_message_ = 0;

		std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> method_channel_;

		std::unique_ptr<flutter::EventChannel<flutter::EncodableValue>> system_screen_brightness_changed_event_channel_;

		ScreenBrightnessChangedStreamHandler* system_screen_brightness_changed_stream_handler_ = nullptr;

		std::unique_ptr<flutter::EventChannel<flutter::EncodableValue>> application_screen_brightness_changed_event_channel_;

		ScreenBrightnessChangedStreamHandler* application_screen_brightness_changed_stream_handler_ = nullptr;

		std::unique_ptr<flutter::EventChannel<flutter::EncodableValue>> auto_brightness_changed_event_channel_;

		ScreenBrightnessChangedStreamHandler* auto_brightness_changed_stream_handler_ = nullptr;

		long minimum_screen_brightness_ = -1;

		long maximum_screen_brightness_ = -1;

		double system_screen_brightness_ = -1.0;

		double application_screen_brightness_ = -1.0;

		bool is_auto_reset_ = true;

		bool is_animate_ = true;

		bool is_paused_ = false;

		bool is_minimized_ = false;

		bool is_system_brightness_stream_listening_ = false;

		bool is_application_brightness_stream_listening_ = false;

		// Serializes Dxva2 physical monitor I/O across the UI thread and the
		// background brightness polling thread. Never acquired while holding
		// poll_mutex_, and poll_mutex_ is never acquired while holding this.
		std::mutex monitor_io_mutex_;

		std::mutex poll_mutex_;

		std::condition_variable poll_cv_;

		std::thread poll_thread_;

		bool poll_stop_ = false;

		bool poll_skip_hardware_ = false;

		HWND poll_window_handler_ = nullptr;

		HWND poll_top_level_window_ = nullptr;

		std::chrono::steady_clock::time_point last_write_time_{};

		bool has_pending_polled_brightness_ = false;

		long pending_polled_min_ = -1;

		long pending_polled_current_ = -1;

		long pending_polled_max_ = -1;

		HMONITOR pending_polled_monitor_ = nullptr;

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

		bool TryReadMonitorBrightness(HWND hwnd, long& minimum_screen_brightness, long& screen_brightness, long& maximum_screen_brightness, HMONITOR& monitor_handler);

		void SetScreenBrightness(long screen_brightness);

		[[nodiscard]] bool HasValidBrightnessRange() const;

		bool EnsureBrightnessRange();

		[[nodiscard]] double GetScreenBrightnessPercentage(long screen_brightness) const;

		[[nodiscard]] long GetScreenBrightnessValueByPercentage(double percentage) const;

		void UpdateBrightnessPolling();

		void StartBrightnessPolling();

		void StopBrightnessPolling();

		void UpdatePollFlags();

		void RecordHardwareWrite();

		void BrightnessPollLoop();

		void HandleBrightnessPolledMessage();

		void SyncSystemBrightnessFromHardware();

		void OnApplicationPause();

		void OnApplicationResume();
	};
}

#endif  // FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_WINDOWS_PLUGIN_H_
