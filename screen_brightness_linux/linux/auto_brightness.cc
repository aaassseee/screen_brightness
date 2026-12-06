#include "auto_brightness.h"

#include <utility>

namespace screen_brightness_linux {
namespace {

constexpr char kPowerSchema[] = "org.gnome.settings-daemon.plugins.power";
constexpr char kAmbientEnabledKey[] = "ambient-enabled";

}  // namespace

AutoBrightness::AutoBrightness() {
  GSettingsSchemaSource* source = g_settings_schema_source_get_default();
  if (source == nullptr) {
    return;
  }

  GSettingsSchema* schema =
      g_settings_schema_source_lookup(source, kPowerSchema, TRUE);
  if (schema == nullptr) {
    return;
  }

  const bool has_key = g_settings_schema_has_key(schema, kAmbientEnabledKey);
  g_settings_schema_unref(schema);
  if (!has_key) {
    return;
  }

  settings_ = g_settings_new(kPowerSchema);
  if (settings_ == nullptr) {
    return;
  }

  handler_id_ = g_signal_connect(settings_, "changed::ambient-enabled",
                                 G_CALLBACK(OnSettingsChanged), this);

  // Report whether the hardware exposes an ambient light sensor (diagnostic).
  if (ProbeSensorProxy()) {
    g_debug("screen_brightness: ambient light sensor detected (iio-sensor-proxy)");
  }
}

AutoBrightness::~AutoBrightness() {
  if (settings_ == nullptr) {
    return;
  }

  if (handler_id_ != 0) {
    g_signal_handler_disconnect(settings_, handler_id_);
    handler_id_ = 0;
  }
  g_clear_object(&settings_);
}

bool AutoBrightness::Get(bool& value) const {
  if (settings_ == nullptr) {
    return false;
  }

  value = g_settings_get_boolean(settings_, kAmbientEnabledKey) != FALSE;
  return true;
}

bool AutoBrightness::Set(bool value) {
  if (settings_ == nullptr) {
    return false;
  }

  return g_settings_set_boolean(settings_, kAmbientEnabledKey,
                                value ? TRUE : FALSE) != FALSE;
}

void AutoBrightness::SetOnChanged(std::function<void(bool)> callback) {
  on_changed_ = std::move(callback);
}

void AutoBrightness::OnSettingsChanged(GSettings* settings, const gchar* key,
                                       gpointer user_data) {
  (void)key;
  AutoBrightness* self = static_cast<AutoBrightness*>(user_data);
  if (self == nullptr || settings == nullptr || !self->on_changed_) {
    return;
  }

  const bool value =
      g_settings_get_boolean(settings, kAmbientEnabledKey) != FALSE;
  self->on_changed_(value);
}

gboolean AutoBrightness::ProbeSensorProxy() {
  GError* error = nullptr;
  GDBusConnection* connection = g_bus_get_sync(G_BUS_TYPE_SYSTEM, nullptr, &error);
  if (connection == nullptr) {
    if (error != nullptr) {
      g_error_free(error);
    }
    return FALSE;
  }

  GVariant* result = g_dbus_connection_call_sync(
      connection, "net.hadess.SensorProxy", "/net/hadess/SensorProxy",
      "org.freedesktop.DBus.Properties", "Get",
      g_variant_new("(ss)", "net.hadess.SensorProxy", "HasAmbientLight"),
      G_VARIANT_TYPE("(v)"), G_DBUS_CALL_FLAGS_NONE, 1000, nullptr, &error);

  gboolean has_sensor = FALSE;
  if (result != nullptr) {
    GVariant* inner = nullptr;
    g_variant_get(result, "(v)", &inner);
    if (inner != nullptr) {
      if (g_variant_is_of_type(inner, G_VARIANT_TYPE_BOOLEAN)) {
        has_sensor = g_variant_get_boolean(inner);
      }
      g_variant_unref(inner);
    }
    g_variant_unref(result);
  } else if (error != nullptr) {
    g_error_free(error);
  }

  g_object_unref(connection);
  return has_sensor;
}

}  // namespace screen_brightness_linux
