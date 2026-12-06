#ifndef FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_LINUX_AUTO_BRIGHTNESS_H_
#define FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_LINUX_AUTO_BRIGHTNESS_H_

#include <gio/gio.h>
#include <glib.h>

#include <functional>

namespace screen_brightness_linux {

// Reports and controls the desktop automatic/adaptive brightness setting.
//
// Linux has no cross-desktop API for this. GNOME exposes it through the
// org.gnome.settings-daemon.plugins.power GSettings schema ("ambient-enabled"
// key), which this class reads, writes and watches. On desktops without that
// schema IsSupported() returns false and callers report the setting as unknown,
// matching the Windows/macOS/iOS/OHOS implementations.
class AutoBrightness {
 public:
  AutoBrightness();
  ~AutoBrightness();

  AutoBrightness(const AutoBrightness&) = delete;
  AutoBrightness& operator=(const AutoBrightness&) = delete;

  // True when the desktop exposes the automatic brightness setting. Writing it
  // can still be rejected - for example when the key is locked by a dconf or
  // GSettings policy - and Set() reports that by returning false.
  bool IsSupported() const { return settings_ != nullptr; }

  // Reads the current value. Returns false (and leaves |value| untouched) when
  // the setting is not supported.
  bool Get(bool& value) const;

  // Writes the value. Returns false when the setting is not supported or the
  // backend rejected the write.
  bool Set(bool value);

  // Called whenever the setting changes outside of this plugin.
  void SetOnChanged(std::function<void(bool)> callback);

 private:
  static void OnSettingsChanged(GSettings* settings, const gchar* key,
                                gpointer user_data);

  GSettings* settings_ = nullptr;
  gulong handler_id_ = 0;
  std::function<void(bool)> on_changed_;
};

}  // namespace screen_brightness_linux

#endif  // FLUTTER_PLUGIN_SCREEN_BRIGHTNESS_LINUX_AUTO_BRIGHTNESS_H_
