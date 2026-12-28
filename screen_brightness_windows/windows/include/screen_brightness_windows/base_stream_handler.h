#ifndef FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_WINDOWS_PLUGIN_BASE_STREAM_HANDLER_H
#define FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_WINDOWS_PLUGIN_BASE_STREAM_HANDLER_H

#include <functional>
#include <utility>

#include <flutter/event_channel.h>
#include <flutter/event_stream_handler_functions.h>
#include <flutter/encodable_value.h>

namespace screen_brightness
{
	template <typename T = flutter::EncodableValue>
	class BaseStreamHandler : public flutter::StreamHandler<T>
	{
	public:
		using OnListenChangedCallback = std::function<void(bool)>;

		explicit BaseStreamHandler(OnListenChangedCallback on_listen_changed = nullptr)
			: on_listen_changed_(std::move(on_listen_changed))
		{
		}

		virtual ~BaseStreamHandler() 
		{
			sink_.reset();
		}

	protected:
		std::unique_ptr<flutter::EventSink<T>> sink_;

		OnListenChangedCallback on_listen_changed_;

		std::unique_ptr<flutter::StreamHandlerError<T>> OnListenInternal(
			const T* arguments,
			std::unique_ptr<flutter::EventSink<T>>&& events) override 
		{
			sink_ = std::move(events);
			if (on_listen_changed_)
			{
				on_listen_changed_(true);
			}
			return nullptr;
		}

		std::unique_ptr<flutter::StreamHandlerError<T>> OnCancelInternal(
			const T* arguments) override
		{
			sink_.reset();
			if (on_listen_changed_)
			{
				on_listen_changed_(false);
			}
			return nullptr;
		}
	};
}

#endif