#include "../include/screen_brightness_windows/screen_brightness_windows_plugin.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#pragma comment(lib, "Dxva2.lib")

namespace screen_brightness
{
	namespace
	{
		constexpr auto kBrightnessPollInterval = std::chrono::milliseconds(500);
		constexpr auto kBrightnessPollErrorBackoff = std::chrono::milliseconds(2000);
		constexpr auto kBrightnessWriteCooldown = std::chrono::milliseconds(500);
		constexpr double kBrightnessChangeEpsilon = 0.001;
		constexpr wchar_t kBrightnessPolledMessageName[] =
			L"com.aaassseee.screen_brightness.BRIGHTNESS_POLLED";
	}

	// static
	void ScreenBrightnessWindowsPlugin::RegisterWithRegistrar(
		flutter::PluginRegistrarWindows* registrar)
	{
		auto plugin = std::make_unique<ScreenBrightnessWindowsPlugin>(registrar);
		auto* plugin_pointer = plugin.get();

		plugin->method_channel_ =
			std::make_unique<flutter::MethodChannel<flutter::EncodableValue>>(
				registrar->messenger(), "github.com/aaassseee/screen_brightness",
				&flutter::StandardMethodCodec::GetInstance());
		plugin->method_channel_->SetMethodCallHandler
		([plugin_pointer](const auto& call, auto result)
			{
				plugin_pointer->HandleMethodCall(call, std::move(result));
			});

		plugin->system_screen_brightness_changed_event_channel_ =
			std::make_unique<flutter::EventChannel<flutter::EncodableValue>>(
				registrar->messenger(), "github.com/aaassseee/screen_brightness/system_brightness_changed",
				&flutter::StandardMethodCodec::GetInstance());

		plugin->system_screen_brightness_changed_stream_handler_ = new ScreenBrightnessChangedStreamHandler(
			[plugin_pointer](const bool is_listening)
			{
				plugin_pointer->is_system_brightness_stream_listening_ = is_listening;
				plugin_pointer->UpdateBrightnessPolling();
			});
		std::unique_ptr<flutter::StreamHandler<flutter::EncodableValue>>
			system_screen_brightness_changed_stream_handler_unique_pointer
		{
			static_cast<flutter::StreamHandler<flutter::EncodableValue>*>(plugin->system_screen_brightness_changed_stream_handler_)
		};
		plugin->system_screen_brightness_changed_event_channel_->SetStreamHandler(std::move(system_screen_brightness_changed_stream_handler_unique_pointer));

		plugin->application_screen_brightness_changed_event_channel_ =
			std::make_unique<flutter::EventChannel<flutter::EncodableValue>>(
				registrar->messenger(), "github.com/aaassseee/screen_brightness/application_brightness_changed",
				&flutter::StandardMethodCodec::GetInstance());

		plugin->application_screen_brightness_changed_stream_handler_ = new ScreenBrightnessChangedStreamHandler(
			[plugin_pointer](const bool is_listening)
			{
				plugin_pointer->is_application_brightness_stream_listening_ = is_listening;
				plugin_pointer->UpdateBrightnessPolling();
			});
		std::unique_ptr<flutter::StreamHandler<flutter::EncodableValue>>
			application_screen_brightness_changed_stream_handler_unique_pointer
		{
			static_cast<flutter::StreamHandler<flutter::EncodableValue>*>(plugin->application_screen_brightness_changed_stream_handler_)
		};
		plugin->application_screen_brightness_changed_event_channel_->SetStreamHandler(std::move(application_screen_brightness_changed_stream_handler_unique_pointer));

		plugin->auto_brightness_changed_event_channel_ =
			std::make_unique<flutter::EventChannel<flutter::EncodableValue>>(
				registrar->messenger(), "github.com/aaassseee/screen_brightness/auto_brightness_changed",
				&flutter::StandardMethodCodec::GetInstance());

		// Windows cannot report the setting, the channel is registered anyway so the
		// Dart side can listen to it without a MissingPluginException.
		plugin->auto_brightness_changed_stream_handler_ = new ScreenBrightnessChangedStreamHandler();
		std::unique_ptr<flutter::StreamHandler<flutter::EncodableValue>>
			auto_brightness_changed_stream_handler_unique_pointer
		{
			static_cast<flutter::StreamHandler<flutter::EncodableValue>*>(plugin->auto_brightness_changed_stream_handler_)
		};
		plugin->auto_brightness_changed_event_channel_->SetStreamHandler(std::move(auto_brightness_changed_stream_handler_unique_pointer));

		registrar->AddPlugin(std::move(plugin));
	}

	ScreenBrightnessWindowsPlugin::ScreenBrightnessWindowsPlugin(
		flutter::PluginRegistrarWindows* registrar) : registrar_(registrar)
	{
		brightness_polled_message_ = RegisterWindowMessageW(kBrightnessPolledMessageName);

		auto* view = registrar->GetView();
		window_handler_ = view != nullptr ? view->GetNativeWindow() : nullptr;
		if (window_handler_ != nullptr)
		{
			HWND root_window = GetAncestor(window_handler_, GA_ROOT);
			ui_top_level_window_ = root_window != nullptr ? root_window : window_handler_;
			poll_window_handler_ = window_handler_;
			poll_top_level_window_ = ui_top_level_window_;

			try
			{
				long current_brightness = -1;
				GetScreenBrightness(minimum_screen_brightness_, current_brightness, maximum_screen_brightness_);
				if (HasValidBrightnessRange() && current_brightness >= 0)
				{
					system_screen_brightness_ = GetScreenBrightnessPercentage(current_brightness);
				}
			}
			catch (const std::exception& exception)
			{
				std::cout << exception.what() << std::endl;
			}
		}

		window_proc_id_ = registrar->RegisterTopLevelWindowProcDelegate
		([this](HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
			{
				return HandleWindowProc(hWnd, message, wParam, lParam);
			});
	}

	ScreenBrightnessWindowsPlugin::~ScreenBrightnessWindowsPlugin()
	{
		StopBrightnessPolling();
		OnApplicationPause();
		registrar_->UnregisterTopLevelWindowProcDelegate(window_proc_id_);
		if (method_channel_ != nullptr)
		{
			method_channel_->SetMethodCallHandler(nullptr);
		}
		if (system_screen_brightness_changed_event_channel_ != nullptr)
		{
			system_screen_brightness_changed_event_channel_->SetStreamHandler(nullptr);
			system_screen_brightness_changed_stream_handler_ = nullptr;
		}
		if (application_screen_brightness_changed_event_channel_ != nullptr)
		{
			application_screen_brightness_changed_event_channel_->SetStreamHandler(nullptr);
			application_screen_brightness_changed_stream_handler_ = nullptr;
		}
		if (auto_brightness_changed_event_channel_ != nullptr)
		{
			auto_brightness_changed_event_channel_->SetStreamHandler(nullptr);
			auto_brightness_changed_stream_handler_ = nullptr;
		}
	}

	void ScreenBrightnessWindowsPlugin::HandleMethodCall(
		const flutter::MethodCall<flutter::EncodableValue>& method_call,
		std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		if (method_call.method_name() == "getSystemScreenBrightness")
		{
			HandleGetSystemScreenBrightnessMethodCall(std::move(result));
			return;
		}

		if (method_call.method_name() == "setSystemScreenBrightness")
		{
			HandleSetSystemScreenBrightnessMethodCall(method_call, std::move(result));
			return;
		}

		if (method_call.method_name() == "getApplicationScreenBrightness")
		{
			HandleGetApplicationScreenBrightnessMethodCall(std::move(result));
			return;
		}

		if (method_call.method_name() == "setApplicationScreenBrightness")
		{
			HandleSetApplicationScreenBrightnessMethodCall(method_call, std::move(result));
			return;
		}

		if (method_call.method_name() == "resetApplicationScreenBrightness")
		{
			HandleResetApplicationScreenBrightnessMethodCall(std::move(result));
			return;
		}

		if (method_call.method_name() == "hasApplicationScreenBrightnessChanged")
		{
			HandleHasApplicationScreenBrightnessChangedMethodCall(std::move(result));
			return;
		}

		if (method_call.method_name() == "isAutoReset")
		{
			HandleIsAutoResetMethodCall(std::move(result));
			return;
		}

		if (method_call.method_name() == "setAutoReset")
		{
			HandleSetAutoResetMethodCall(method_call, std::move(result));
			return;
		}

		if (method_call.method_name() == "isAutoBrightness")
		{
			HandleIsAutoBrightnessMethodCall(std::move(result));
			return;
		}

		if (method_call.method_name() == "setAutoBrightness")
		{
			HandleSetAutoBrightnessMethodCall(method_call, std::move(result));
			return;
		}

		if (method_call.method_name() == "isAnimate")
		{
			HandleIsAnimateMethodCall(std::move(result));
			return;
		}

		if (method_call.method_name() == "setAnimate")
		{
			HandleSetAnimateMethodCall(method_call, std::move(result));
			return;
		}

		if (method_call.method_name() == "canChangeSystemBrightness")
		{
			HandleCanChangeSystemBrightnessMethodCall(std::move(result));
			return;
		}

		result->NotImplemented();
	}

	void ScreenBrightnessWindowsPlugin::HandleGetSystemScreenBrightnessMethodCall(const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		if (application_screen_brightness_ < 0 && window_handler_ != nullptr)
		{
			try
			{
				long current_brightness = -1;
				GetScreenBrightness(minimum_screen_brightness_, current_brightness, maximum_screen_brightness_);
				if (HasValidBrightnessRange() && current_brightness >= 0)
				{
					const double live_brightness = GetScreenBrightnessPercentage(current_brightness);
					if (system_screen_brightness_ < 0)
					{
						system_screen_brightness_ = live_brightness;
					}
					result->Success(live_brightness);
					return;
				}
			}
			catch (const std::exception&)
			{
				// Fall back to cached system_screen_brightness_ below.
			}
		}

		if (system_screen_brightness_ < 0)
		{
			result->Error("-11", "Could not found system screen brightness value");
			return;
		}

		result->Success(system_screen_brightness_);
	}

	const flutter::EncodableMap* ScreenBrightnessWindowsPlugin::ArgumentsOf(
		const flutter::MethodCall<flutter::EncodableValue>& call)
	{
		const flutter::EncodableValue* arguments = call.arguments();
		return arguments == nullptr ? nullptr : std::get_if<flutter::EncodableMap>(arguments);
	}

	const flutter::EncodableValue* ScreenBrightnessWindowsPlugin::ArgumentOf(
		const flutter::MethodCall<flutter::EncodableValue>& call, const char* key)
	{
		const flutter::EncodableMap* args = ArgumentsOf(call);
		if (args == nullptr)
		{
			return nullptr;
		}

		const auto argument = args->find(flutter::EncodableValue(key));
		return argument == args->end() ? nullptr : &argument->second;
	}

	void ScreenBrightnessWindowsPlugin::HandleSetSystemScreenBrightnessMethodCall(const flutter::MethodCall<flutter::EncodableValue>& call, std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		if (window_handler_ == nullptr)
		{
			result->Error("-10", "Unexpected error on window handler");
			return;
		}

		const double* brightness = std::get_if<double>(ArgumentOf(call, "brightness"));
		if (brightness == nullptr || std::isnan(*brightness))
		{
			result->Error("-2", "Unexpected error on null brightness");
			return;
		}

		if (!EnsureBrightnessRange())
		{
			result->Error("-1", "Unable to change system screen brightness");
			return;
		}

		const double clamped_brightness = std::clamp(*brightness, 0.0, 1.0);

		const long brightness_value = GetScreenBrightnessValueByPercentage(clamped_brightness);
		const double applied_brightness = GetScreenBrightnessPercentage(brightness_value);
		try
		{
			if (application_screen_brightness_ < 0)
			{
				SetScreenBrightness(brightness_value);
			}
			system_screen_brightness_ = applied_brightness;
			HandleSystemScreenBrightnessChanged(applied_brightness);
			if (application_screen_brightness_ < 0)
			{
				HandleApplicationScreenBrightnessChanged(applied_brightness);
			}
			result->Success();
		}
		catch (const std::exception& exception)
		{
			result->Error("-1", "Unable to change system screen brightness", exception.what());
		}
	}

	void ScreenBrightnessWindowsPlugin::HandleSystemScreenBrightnessChanged(const double brightness)
	{
		if (system_screen_brightness_changed_stream_handler_ == nullptr || brightness < 0)
		{
			return;
		}

		system_screen_brightness_changed_stream_handler_->AddScreenBrightnessToEventSink(
			std::clamp(brightness, 0.0, 1.0));
	}

	void ScreenBrightnessWindowsPlugin::HandleGetApplicationScreenBrightnessMethodCall(const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		if (window_handler_ == nullptr)
		{
			result->Error("-10", "Unexpected error on window handler");
			return;
		}

		try
		{
			long application_screen_brightness = -1;
			GetScreenBrightness(minimum_screen_brightness_, application_screen_brightness, maximum_screen_brightness_);
			result->Success(GetScreenBrightnessPercentage(application_screen_brightness));
		}
		catch (const std::exception& exception)
		{
			result->Error("-11", "Could not found application screen brightness", exception.what());
		}
	}

	void ScreenBrightnessWindowsPlugin::HandleSetApplicationScreenBrightnessMethodCall(const flutter::MethodCall<flutter::EncodableValue>& call, const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		if (window_handler_ == nullptr)
		{
			result->Error("-10", "Unexpected error on window handler");
			return;
		}

		const double* brightness = std::get_if<double>(ArgumentOf(call, "brightness"));
		if (brightness == nullptr || std::isnan(*brightness))
		{
			result->Error("-2", "Unexpected error on null brightness");
			return;
		}

		// Capture the current hardware brightness before applying the first
		// override so external changes made while focused are not lost on reset.
		if (application_screen_brightness_ < 0)
		{
			try
			{
				long current_brightness = -1;
				GetScreenBrightness(minimum_screen_brightness_, current_brightness, maximum_screen_brightness_);
				if (HasValidBrightnessRange() && current_brightness >= 0)
				{
					system_screen_brightness_ = GetScreenBrightnessPercentage(current_brightness);
				}
			}
			catch (const std::exception&)
			{
				// Avoid retrying GetScreenBrightness back-to-back; fall back to
				// any already-valid cached range below.
			}

			if (!HasValidBrightnessRange())
			{
				result->Error("-1", "Unable to change application screen brightness");
				return;
			}
		}
		else if (!EnsureBrightnessRange())
		{
			result->Error("-1", "Unable to change application screen brightness");
			return;
		}

		const double clamped_brightness = std::clamp(*brightness, 0.0, 1.0);
		const long brightness_value = GetScreenBrightnessValueByPercentage(clamped_brightness);
		const double applied_brightness = GetScreenBrightnessPercentage(brightness_value);
		try
		{
			SetScreenBrightness(brightness_value);

			application_screen_brightness_ = applied_brightness;
			is_paused_ = false;
			UpdatePollFlags();
			HandleApplicationScreenBrightnessChanged(applied_brightness);
			result->Success();
		}
		catch (const std::exception& exception)
		{
			result->Error("-1", "Unable to change application screen brightness", exception.what());
		}
	}

	void ScreenBrightnessWindowsPlugin::HandleResetApplicationScreenBrightnessMethodCall(std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		if (window_handler_ == nullptr)
		{
			result->Error("-10", "Unexpected error on window handler");
			return;
		}

		if (application_screen_brightness_ < 0)
		{
			double current_brightness = system_screen_brightness_;
			try
			{
				long raw_brightness = -1;
				GetScreenBrightness(minimum_screen_brightness_, raw_brightness, maximum_screen_brightness_);
				if (HasValidBrightnessRange() && raw_brightness >= 0)
				{
					current_brightness = GetScreenBrightnessPercentage(raw_brightness);
				}
			}
			catch (const std::exception&)
			{
				// Fall back to the cached system brightness if available.
			}
			if (current_brightness >= 0)
			{
				HandleApplicationScreenBrightnessChanged(current_brightness);
			}
			result->Success();
			return;
		}

		if (system_screen_brightness_ < 0)
		{
			result->Error("-2", "Unexpected error on null brightness");
			return;
		}

		if (!EnsureBrightnessRange())
		{
			result->Error("-1", "Unable to reset application screen brightness");
			return;
		}

		try
		{
			SetScreenBrightness(GetScreenBrightnessValueByPercentage(system_screen_brightness_));

			application_screen_brightness_ = -1.0;
			UpdatePollFlags();
			HandleApplicationScreenBrightnessChanged(system_screen_brightness_);
			result->Success();
		}
		catch (const std::exception& exception)
		{
			result->Error("-1", "Unable to reset application screen brightness", exception.what());
		}
	}

	void ScreenBrightnessWindowsPlugin::HandleApplicationScreenBrightnessChanged(const double brightness)
	{
		if (application_screen_brightness_changed_stream_handler_ == nullptr || brightness < 0)
		{
			return;
		}

		application_screen_brightness_changed_stream_handler_->AddScreenBrightnessToEventSink(
			std::clamp(brightness, 0.0, 1.0));
	}

	void ScreenBrightnessWindowsPlugin::HandleHasApplicationScreenBrightnessChangedMethodCall(const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result) const
	{
		result->Success(application_screen_brightness_ >= 0);
	}

	void ScreenBrightnessWindowsPlugin::HandleIsAutoResetMethodCall(const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		result->Success(is_auto_reset_);
	}

	void ScreenBrightnessWindowsPlugin::HandleSetAutoResetMethodCall(const flutter::MethodCall<flutter::EncodableValue>& call, const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		const bool* is_auto_reset = std::get_if<bool>(ArgumentOf(call, "isAutoReset"));
		if (is_auto_reset == nullptr)
		{
			result->Error("-2", "Unexpected error on null isAutoReset");
			return;
		}

		is_auto_reset_ = *is_auto_reset;
		result->Success();
	}

	void ScreenBrightnessWindowsPlugin::HandleIsAutoBrightnessMethodCall(const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		// Windows does not expose a simple API for adaptive brightness across all systems in this plugin.
		// Return null to indicate the setting is unknown/unsupported.
		result->Success();
	}

	void ScreenBrightnessWindowsPlugin::HandleSetAutoBrightnessMethodCall(const flutter::MethodCall<flutter::EncodableValue>& call, const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		const bool* is_auto_brightness = std::get_if<bool>(ArgumentOf(call, "isAutoBrightness"));
		if (is_auto_brightness == nullptr)
		{
			result->Error("-2", "Unexpected error on null isAutoBrightness");
			return;
		}

		// Report the unsupported operation instead of pretending it was applied,
		// so callers can react to it.
		result->Error("-1", "Unable to change auto brightness mode");
	}

	void ScreenBrightnessWindowsPlugin::HandleIsAnimateMethodCall(const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		result->Success(is_animate_);
	}

	void ScreenBrightnessWindowsPlugin::HandleSetAnimateMethodCall(const flutter::MethodCall<flutter::EncodableValue>& call, const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		const bool* is_animate = std::get_if<bool>(ArgumentOf(call, "isAnimate"));
		if (is_animate == nullptr)
		{
			result->Error("-2", "Unexpected error on null isAnimate");
			return;
		}

		is_animate_ = *is_animate;
		result->Success();
	}

	void ScreenBrightnessWindowsPlugin::HandleCanChangeSystemBrightnessMethodCall(const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		result->Success(EnsureBrightnessRange());
	}

	std::optional<LRESULT> ScreenBrightnessWindowsPlugin::HandleWindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
	{
		if (hWnd != nullptr && hWnd != ui_top_level_window_ && window_handler_ != nullptr)
		{
			ui_top_level_window_ = hWnd;
			std::lock_guard<std::mutex> lock(poll_mutex_);
			poll_top_level_window_ = hWnd;
		}

		if (brightness_polled_message_ != 0 && message == brightness_polled_message_)
		{
			HandleBrightnessPolledMessage();
			return 0;
		}

		switch (message)
		{
		case WM_SIZE:
			switch (wParam)
			{
			case SIZE_MINIMIZED:
				is_minimized_ = true;
				if (!is_auto_reset_)
				{
					return std::nullopt;
				}

				OnApplicationPause();
				break;

			case SIZE_MAXIMIZED:
			case SIZE_RESTORED:
				{
					const bool was_minimized = is_minimized_;
					is_minimized_ = false;
					if (is_paused_)
					{
						OnApplicationResume();
					}
					else if (was_minimized && application_screen_brightness_ < 0)
					{
						SyncSystemBrightnessFromHardware();
					}
				}
				break;
			}
			break;

		case WM_CLOSE:
			OnApplicationPause();
			break;

		case WM_DESTROY:
			OnApplicationPause();
			StopBrightnessPolling();
			window_handler_ = nullptr;
			ui_top_level_window_ = nullptr;
			{
				std::lock_guard<std::mutex> lock(poll_mutex_);
				poll_window_handler_ = nullptr;
				poll_top_level_window_ = nullptr;
			}
			break;

		case WM_ACTIVATEAPP:
			bool is_activate = bool(wParam);
			if (is_activate)
			{
				if (is_paused_)
				{
					OnApplicationResume();
				}
				else if (application_screen_brightness_ < 0)
				{
					SyncSystemBrightnessFromHardware();
				}
				break;
			}
			if (is_auto_reset_)
			{
				OnApplicationPause();
			}
			break;
		}

		// allow another plugin to process message
		return std::nullopt;
	}

	bool ScreenBrightnessWindowsPlugin::TryReadMonitorBrightness(
		HWND hwnd,
		long& minimum_screen_brightness,
		long& screen_brightness,
		long& maximum_screen_brightness,
		HMONITOR& monitor_handler)
	{
		if (hwnd == nullptr)
		{
			return false;
		}

		std::lock_guard<std::mutex> io_lock(monitor_io_mutex_);

		DWORD physical_monitor_array_size = 0;
		HMONITOR resolved_monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY);
		DWORD minimum_brightness = 0, brightness = 0, maximum_brightness = 0;

		if (!GetNumberOfPhysicalMonitorsFromHMONITOR(resolved_monitor, &physical_monitor_array_size) ||
			physical_monitor_array_size == 0)
		{
			return false;
		}

		std::vector<PHYSICAL_MONITOR> physical_monitors(physical_monitor_array_size);

		if (!GetPhysicalMonitorsFromHMONITOR(resolved_monitor, physical_monitor_array_size, physical_monitors.data()))
		{
			return false;
		}

		const BOOL success = GetMonitorBrightness(
			physical_monitors[0].hPhysicalMonitor, &minimum_brightness, &brightness, &maximum_brightness);
		DestroyPhysicalMonitors(physical_monitor_array_size, physical_monitors.data());

		if (!success)
		{
			return false;
		}

		minimum_screen_brightness = static_cast<long>(minimum_brightness);
		screen_brightness = static_cast<long>(brightness);
		maximum_screen_brightness = static_cast<long>(maximum_brightness);
		monitor_handler = resolved_monitor;
		return true;
	}

	void ScreenBrightnessWindowsPlugin::GetScreenBrightness(long& minimum_screen_brightness, long& screen_brightness, long& maximum_screen_brightness)
	{
		HMONITOR monitor_handler = nullptr;
		if (!TryReadMonitorBrightness(
			window_handler_,
			minimum_screen_brightness,
			screen_brightness,
			maximum_screen_brightness,
			monitor_handler))
		{
			throw std::runtime_error("Problem getting monitor brightness");
		}

		current_monitor_ = monitor_handler;
	}

	void ScreenBrightnessWindowsPlugin::SetScreenBrightness(const long screen_brightness)
	{
		if (screen_brightness < 0)
		{
			throw std::runtime_error("Invalid screen brightness");
		}

		if (window_handler_ == nullptr)
		{
			throw std::runtime_error("Invalid window handler");
		}

		RecordHardwareWrite();

		BOOL success = FALSE;
		{
			std::lock_guard<std::mutex> io_lock(monitor_io_mutex_);

			DWORD physical_monitor_array_size = 0;
			HMONITOR monitor_handler = MonitorFromWindow(window_handler_, MONITOR_DEFAULTTOPRIMARY);

			if (!GetNumberOfPhysicalMonitorsFromHMONITOR(monitor_handler, &physical_monitor_array_size) ||
				physical_monitor_array_size == 0)
			{
				throw std::runtime_error("Problem getting numbers of monitor");
			}

			std::vector<PHYSICAL_MONITOR> physical_monitors(physical_monitor_array_size);

			if (!GetPhysicalMonitorsFromHMONITOR(monitor_handler, physical_monitor_array_size, physical_monitors.data()))
			{
				throw std::runtime_error("Problem getting physical monitors");
			}

			success = SetMonitorBrightness(
				physical_monitors[0].hPhysicalMonitor,
				static_cast<DWORD>(screen_brightness));
			DestroyPhysicalMonitors(physical_monitor_array_size, physical_monitors.data());
		}

		RecordHardwareWrite();

		if (!success)
		{
			throw std::runtime_error("Problem setting monitor brightness");
		}
	}

	bool ScreenBrightnessWindowsPlugin::HasValidBrightnessRange() const
	{
		return minimum_screen_brightness_ >= 0 && maximum_screen_brightness_ > minimum_screen_brightness_;
	}

	bool ScreenBrightnessWindowsPlugin::EnsureBrightnessRange()
	{
		if (window_handler_ == nullptr)
		{
			return false;
		}

		const HMONITOR active_monitor = MonitorFromWindow(window_handler_, MONITOR_DEFAULTTOPRIMARY);
		if (HasValidBrightnessRange() && active_monitor == current_monitor_)
		{
			return true;
		}

		try
		{
			long current_brightness = -1;
			GetScreenBrightness(minimum_screen_brightness_, current_brightness, maximum_screen_brightness_);
			if (system_screen_brightness_ < 0 && HasValidBrightnessRange() && current_brightness >= 0)
			{
				system_screen_brightness_ = GetScreenBrightnessPercentage(current_brightness);
			}
		}
		catch (const std::exception&)
		{
			return false;
		}

		return HasValidBrightnessRange();
	}

	double ScreenBrightnessWindowsPlugin::GetScreenBrightnessPercentage(const long screen_brightness) const
	{
		if (screen_brightness < 0 || !HasValidBrightnessRange())
		{
			return 0;
		}

		const double percentage = static_cast<double>(screen_brightness - minimum_screen_brightness_) / (maximum_screen_brightness_ - minimum_screen_brightness_);
		return std::clamp(percentage, 0.0, 1.0);
	}

	long ScreenBrightnessWindowsPlugin::GetScreenBrightnessValueByPercentage(const double percentage) const
	{
		if (!HasValidBrightnessRange())
		{
			return -1;
		}

		return static_cast<long>(std::lround((percentage * (maximum_screen_brightness_ - minimum_screen_brightness_)) + minimum_screen_brightness_));
	}

	void ScreenBrightnessWindowsPlugin::UpdateBrightnessPolling()
	{
		UpdatePollFlags();
		const bool should_poll =
			(is_system_brightness_stream_listening_ || is_application_brightness_stream_listening_) &&
			window_handler_ != nullptr &&
			brightness_polled_message_ != 0;
		if (should_poll)
		{
			StartBrightnessPolling();
		}
		else
		{
			StopBrightnessPolling();
		}
	}

	void ScreenBrightnessWindowsPlugin::StartBrightnessPolling()
	{
		if (poll_thread_.joinable())
		{
			return;
		}

		// Re-resolve the top-level window here because RegisterPlugins() runs
		// before SetParent() attaches the FlutterView to its top-level HWND.
		if (window_handler_ != nullptr)
		{
			HWND root_window = GetAncestor(window_handler_, GA_ROOT);
			if (root_window != nullptr)
			{
				ui_top_level_window_ = root_window;
			}
		}

		{
			std::lock_guard<std::mutex> lock(poll_mutex_);
			poll_stop_ = false;
			poll_window_handler_ = window_handler_;
			poll_top_level_window_ = ui_top_level_window_;
			poll_skip_hardware_ = !is_paused_ && application_screen_brightness_ >= 0;
		}

		poll_thread_ = std::thread([this]()
			{
				BrightnessPollLoop();
			});
	}

	void ScreenBrightnessWindowsPlugin::StopBrightnessPolling()
	{
		{
			std::lock_guard<std::mutex> lock(poll_mutex_);
			poll_stop_ = true;
			has_pending_polled_brightness_ = false;
		}
		poll_cv_.notify_all();

		if (poll_thread_.joinable())
		{
			poll_thread_.join();
		}
	}

	void ScreenBrightnessWindowsPlugin::UpdatePollFlags()
	{
		std::lock_guard<std::mutex> lock(poll_mutex_);
		poll_skip_hardware_ = !is_paused_ && application_screen_brightness_ >= 0;
		if (poll_skip_hardware_)
		{
			has_pending_polled_brightness_ = false;
		}
	}

	void ScreenBrightnessWindowsPlugin::RecordHardwareWrite()
	{
		std::lock_guard<std::mutex> lock(poll_mutex_);
		last_write_time_ = std::chrono::steady_clock::now();
		has_pending_polled_brightness_ = false;
	}

	void ScreenBrightnessWindowsPlugin::BrightnessPollLoop()
	{
		auto next_wait = kBrightnessPollInterval;
		while (true)
		{
			HWND hwnd = nullptr;
			bool skip_hardware = false;
			std::chrono::steady_clock::time_point last_write{};
			{
				std::unique_lock<std::mutex> lock(poll_mutex_);
				poll_cv_.wait_for(lock, next_wait, [this]() { return poll_stop_; });
				if (poll_stop_)
				{
					return;
				}
				hwnd = poll_window_handler_;
				skip_hardware = poll_skip_hardware_;
				last_write = last_write_time_;
			}

			if (hwnd == nullptr || skip_hardware)
			{
				next_wait = kBrightnessPollInterval;
				continue;
			}

			const auto now = std::chrono::steady_clock::now();
			if (last_write != std::chrono::steady_clock::time_point{} &&
				now - last_write < kBrightnessWriteCooldown)
			{
				next_wait = kBrightnessPollInterval;
				continue;
			}

			long min_b = -1;
			long cur_b = -1;
			long max_b = -1;
			HMONITOR monitor = nullptr;
			if (!TryReadMonitorBrightness(hwnd, min_b, cur_b, max_b, monitor))
			{
				next_wait = kBrightnessPollErrorBackoff;
				continue;
			}

			next_wait = kBrightnessPollInterval;

			HWND notify_hwnd = nullptr;
			{
				std::lock_guard<std::mutex> lock(poll_mutex_);
				if (poll_stop_)
				{
					return;
				}
				if (poll_skip_hardware_ ||
					(last_write_time_ != std::chrono::steady_clock::time_point{} &&
					 std::chrono::steady_clock::now() - last_write_time_ < kBrightnessWriteCooldown))
				{
					continue;
				}
				pending_polled_min_ = min_b;
				pending_polled_current_ = cur_b;
				pending_polled_max_ = max_b;
				pending_polled_monitor_ = monitor;
				has_pending_polled_brightness_ = true;
				notify_hwnd = poll_top_level_window_;
			}

			if (notify_hwnd != nullptr && brightness_polled_message_ != 0)
			{
				if (notify_hwnd == hwnd)
				{
					HWND root_window = GetAncestor(hwnd, GA_ROOT);
					if (root_window != nullptr)
					{
						notify_hwnd = root_window;
					}
				}
				PostMessageW(notify_hwnd, brightness_polled_message_, 0, 0);
			}
		}
	}

	void ScreenBrightnessWindowsPlugin::HandleBrightnessPolledMessage()
	{
		long min_b = -1;
		long cur_b = -1;
		long max_b = -1;
		HMONITOR monitor = nullptr;
		{
			std::lock_guard<std::mutex> lock(poll_mutex_);
			if (!has_pending_polled_brightness_)
			{
				return;
			}
			has_pending_polled_brightness_ = false;
			min_b = pending_polled_min_;
			cur_b = pending_polled_current_;
			max_b = pending_polled_max_;
			monitor = pending_polled_monitor_;
		}

		if (!is_paused_ && application_screen_brightness_ >= 0)
		{
			return;
		}

		if (min_b < 0 || max_b <= min_b || cur_b < 0)
		{
			return;
		}

		minimum_screen_brightness_ = min_b;
		maximum_screen_brightness_ = max_b;
		current_monitor_ = monitor;

		const double brightness = GetScreenBrightnessPercentage(cur_b);
		if (system_screen_brightness_ >= 0 &&
			std::fabs(brightness - system_screen_brightness_) < kBrightnessChangeEpsilon)
		{
			return;
		}

		system_screen_brightness_ = brightness;
		HandleSystemScreenBrightnessChanged(brightness);
		if (application_screen_brightness_ < 0)
		{
			HandleApplicationScreenBrightnessChanged(brightness);
		}
	}

	void ScreenBrightnessWindowsPlugin::SyncSystemBrightnessFromHardware()
	{
		if (window_handler_ == nullptr)
		{
			return;
		}

		try
		{
			long current_brightness = -1;
			GetScreenBrightness(minimum_screen_brightness_, current_brightness, maximum_screen_brightness_);
			if (HasValidBrightnessRange() && current_brightness >= 0)
			{
				const double new_brightness = GetScreenBrightnessPercentage(current_brightness);
				const bool changed = system_screen_brightness_ < 0 ||
					std::fabs(new_brightness - system_screen_brightness_) >= kBrightnessChangeEpsilon;
				system_screen_brightness_ = new_brightness;
				if (changed)
				{
					HandleSystemScreenBrightnessChanged(system_screen_brightness_);
					if (application_screen_brightness_ < 0)
					{
						HandleApplicationScreenBrightnessChanged(system_screen_brightness_);
					}
				}
			}
		}
		catch (const std::exception& exception)
		{
			std::cout << exception.what() << std::endl;
		}
	}

	void ScreenBrightnessWindowsPlugin::OnApplicationPause() {
		if (is_paused_)
		{
			return;
		}

		if (application_screen_brightness_ >= 0 && system_screen_brightness_ >= 0)
		{
			if (!EnsureBrightnessRange())
			{
				return;
			}

			try {
				SetScreenBrightness(GetScreenBrightnessValueByPercentage(system_screen_brightness_));
			}
			catch (const std::exception& exception)
			{
				std::cout << exception.what() << std::endl;
				return;
			}
		}

		is_paused_ = true;
		UpdatePollFlags();
	}

	void ScreenBrightnessWindowsPlugin::OnApplicationResume() {
		if (!is_paused_)
		{
			return;
		}
		is_paused_ = false;
		UpdatePollFlags();

		SyncSystemBrightnessFromHardware();
		if (application_screen_brightness_ < 0)
		{
			return;
		}

		if (!EnsureBrightnessRange())
		{
			return;
		}

		try
		{
			SetScreenBrightness(GetScreenBrightnessValueByPercentage(application_screen_brightness_));
		}
		catch (const std::exception& exception)
		{
			std::cout << exception.what() << std::endl;
		}
	}
}
