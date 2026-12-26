#include "../include/screen_brightness_windows/screen_brightness_windows_plugin.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#pragma comment(lib, "Dxva2.lib")

namespace screen_brightness
{

	// static
	void ScreenBrightnessWindowsPlugin::RegisterWithRegistrar(
		flutter::PluginRegistrarWindows* registrar)
	{
		auto plugin = std::make_unique<ScreenBrightnessWindowsPlugin>(registrar);

		const auto method_channel =
			std::make_unique<flutter::MethodChannel<flutter::EncodableValue>>(
				registrar->messenger(), "github.com/aaassseee/screen_brightness",
				&flutter::StandardMethodCodec::GetInstance());
		method_channel->SetMethodCallHandler
		([plugin_pointer = plugin.get()](const auto& call, auto result)
			{
				plugin_pointer->HandleMethodCall(call, std::move(result));
			});

		const auto system_screen_brightness_changed_event_channel =
			std::make_unique<flutter::EventChannel<flutter::EncodableValue>>(
				registrar->messenger(), "github.com/aaassseee/screen_brightness/system_brightness_changed",
				&flutter::StandardMethodCodec::GetInstance());

		plugin->system_screen_brightness_changed_stream_handler_ = new ScreenBrightnessChangedStreamHandler();
		std::unique_ptr<flutter::StreamHandler<flutter::EncodableValue>>
			system_screen_brightness_changed_stream_handler_unique_pointer
		{
			static_cast<flutter::StreamHandler<flutter::EncodableValue>*>(plugin->system_screen_brightness_changed_stream_handler_)
		};
		system_screen_brightness_changed_event_channel->SetStreamHandler(std::move(system_screen_brightness_changed_stream_handler_unique_pointer));

		const auto application_screen_brightness_changed_event_channel =
			std::make_unique<flutter::EventChannel<flutter::EncodableValue>>(
				registrar->messenger(), "github.com/aaassseee/screen_brightness/application_brightness_changed",
				&flutter::StandardMethodCodec::GetInstance());

		plugin->application_screen_brightness_changed_stream_handler_ = new ScreenBrightnessChangedStreamHandler();
		std::unique_ptr<flutter::StreamHandler<flutter::EncodableValue>>
			application_screen_brightness_changed_stream_handler_unique_pointer
		{
			static_cast<flutter::StreamHandler<flutter::EncodableValue>*>(plugin->application_screen_brightness_changed_stream_handler_)
		};
		application_screen_brightness_changed_event_channel->SetStreamHandler(std::move(application_screen_brightness_changed_stream_handler_unique_pointer));

		const auto auto_brightness_changed_event_channel =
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
		auto_brightness_changed_event_channel->SetStreamHandler(std::move(auto_brightness_changed_stream_handler_unique_pointer));

		registrar->AddPlugin(std::move(plugin));
	}

	ScreenBrightnessWindowsPlugin::ScreenBrightnessWindowsPlugin(
		flutter::PluginRegistrarWindows* registrar) : registrar_(registrar)
	{
		auto* view = registrar->GetView();
		window_handler_ = view != nullptr ? view->GetNativeWindow() : nullptr;
		if (window_handler_ != nullptr)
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
		OnApplicationPause();
		registrar_->UnregisterTopLevelWindowProcDelegate(window_proc_id_);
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
		if (system_screen_brightness_ < 0 && application_screen_brightness_ < 0 && window_handler_ != nullptr)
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
				// Keep system_screen_brightness_ unset and report -11 below.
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

		// Refresh the active monitor's brightness range in case the window moved
		// to another display.
		try
		{
			long current_brightness = -1;
			GetScreenBrightness(minimum_screen_brightness_, current_brightness, maximum_screen_brightness_);
		}
		catch (const std::exception&)
		{
			// Fall through to EnsureBrightnessRange() below.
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
			result->Success(nullptr);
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

		// Refresh the active monitor's brightness range (and capture the current
		// hardware brightness before applying the first override so external
		// changes made while focused are not lost on reset).
		try
		{
			long current_brightness = -1;
			GetScreenBrightness(minimum_screen_brightness_, current_brightness, maximum_screen_brightness_);
			if (application_screen_brightness_ < 0 && HasValidBrightnessRange() && current_brightness >= 0)
			{
				system_screen_brightness_ = GetScreenBrightnessPercentage(current_brightness);
			}
		}
		catch (const std::exception&)
		{
			// Fall through to EnsureBrightnessRange() below.
		}

		if (!EnsureBrightnessRange())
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
			HandleApplicationScreenBrightnessChanged(applied_brightness);
			result->Success(nullptr);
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
			result->Success(nullptr);
			return;
		}

		if (system_screen_brightness_ < 0)
		{
			result->Error("-2", "Unexpected error on null brightness");
			return;
		}

		try
		{
			long ignored_brightness = -1;
			GetScreenBrightness(minimum_screen_brightness_, ignored_brightness, maximum_screen_brightness_);
		}
		catch (const std::exception&)
		{
			// Fall through to EnsureBrightnessRange() below.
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
			HandleApplicationScreenBrightnessChanged(system_screen_brightness_);
			result->Success(nullptr);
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
		result->Success(nullptr);
	}

	void ScreenBrightnessWindowsPlugin::HandleIsAutoBrightnessMethodCall(const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		// Windows does not expose a simple API for adaptive brightness across all systems in this plugin.
		// Return null to indicate the setting is unknown/unsupported.
		result->Success(nullptr);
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
		result->Success(nullptr);
	}

	void ScreenBrightnessWindowsPlugin::HandleCanChangeSystemBrightnessMethodCall(const std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result)
	{
		result->Success(EnsureBrightnessRange());
	}

	std::optional<LRESULT> ScreenBrightnessWindowsPlugin::HandleWindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
	{
		switch (message)
		{
		case WM_SIZE:
			switch (wParam)
			{
			case SIZE_MINIMIZED:
				if (!is_auto_reset_)
				{
					return std::nullopt;
				}

				OnApplicationPause();
				break;

			case SIZE_MAXIMIZED:
			case SIZE_RESTORED:
				OnApplicationResume();
				break;
			}
			break;

		case WM_DESTROY:
		case WM_CLOSE:
			OnApplicationPause();
			break;

		case WM_ACTIVATEAPP:
			bool is_activate = bool(wParam);
			if (is_activate)
			{
				OnApplicationResume();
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

	void ScreenBrightnessWindowsPlugin::GetScreenBrightness(long& minimum_screen_brightness, long& screen_brightness, long& maximum_screen_brightness)
	{
		DWORD physical_monitor_array_size = 0;
		HMONITOR monitor_handler = MonitorFromWindow(window_handler_, MONITOR_DEFAULTTOPRIMARY);
		DWORD minimum_brightness_ = 0, brightness_ = 0, maximum_brightness_ = 0;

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

		const BOOL success = GetMonitorBrightness(
			physical_monitors[0].hPhysicalMonitor, &minimum_brightness_, &brightness_, &maximum_brightness_);
		DestroyPhysicalMonitors(physical_monitor_array_size, physical_monitors.data());

		if (!success)
		{
			throw std::runtime_error("Problem getting monitor brightness");
		}

		minimum_screen_brightness = minimum_brightness_;
		screen_brightness = brightness_;
		maximum_screen_brightness = maximum_brightness_;
	}

	void ScreenBrightnessWindowsPlugin::SetScreenBrightness(const long screen_brightness)
	{
		if (screen_brightness < 0)
		{
			throw std::runtime_error("Invalid screen brightness");
		}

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

		const BOOL success = SetMonitorBrightness(physical_monitors[0].hPhysicalMonitor, screen_brightness);
		DestroyPhysicalMonitors(physical_monitor_array_size, physical_monitors.data());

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
		if (HasValidBrightnessRange())
		{
			return true;
		}
		if (window_handler_ == nullptr)
		{
			return false;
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

	void ScreenBrightnessWindowsPlugin::OnApplicationPause() {
		if (is_paused_)
		{
			return;
		}

		if (application_screen_brightness_ >= 0 && system_screen_brightness_ >= 0)
		{
			try
			{
				long ignored_brightness = -1;
				GetScreenBrightness(minimum_screen_brightness_, ignored_brightness, maximum_screen_brightness_);
			}
			catch (const std::exception&)
			{
				// Fall back to the cached range if available.
			}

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
	}

	void ScreenBrightnessWindowsPlugin::OnApplicationResume() {
		if (!is_paused_)
		{
			return;
		}
		is_paused_ = false;

		try
		{
			long current_brightness = -1;
			GetScreenBrightness(minimum_screen_brightness_, current_brightness, maximum_screen_brightness_);
			if (HasValidBrightnessRange() && current_brightness >= 0)
			{
				system_screen_brightness_ = GetScreenBrightnessPercentage(current_brightness);
				HandleSystemScreenBrightnessChanged(system_screen_brightness_);
				if (application_screen_brightness_ < 0)
				{
					HandleApplicationScreenBrightnessChanged(system_screen_brightness_);
					return;
				}
			}
			else if (application_screen_brightness_ < 0)
			{
				return;
			}
		}
		catch (const std::exception& exception)
		{
			std::cout << exception.what() << std::endl;
			if (application_screen_brightness_ < 0)
			{
				return;
			}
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
