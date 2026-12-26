#include "include/screen_brightness_linux/screen_brightness_linux_plugin.h"

#include <flutter_linux/flutter_linux.h>
#include <gtk/gtk.h>
#include <algorithm>
#include <cmath>
#include <cstring>

#include "auto_brightness.h"
#include "brightness_backend.h"

#define SCREEN_BRIGHTNESS_LINUX_PLUGIN(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj), screen_brightness_linux_plugin_get_type(), \
                              ScreenBrightnessLinuxPlugin))

// g_object_new() zeroes the instance and does not run C++ member initializers;
// non-zero defaults are set in screen_brightness_linux_plugin_init().
struct _ScreenBrightnessLinuxPlugin {
    GObject parent_instance;

    // Weak pointers to the event channels owned by FlBinaryMessenger so the
    // channel -> plugin user_data reference does not form a retain cycle.
    FlEventChannel *system_screen_brightness_changed_event_channel;

    FlEventChannel *application_screen_brightness_changed_event_channel;

    FlEventChannel *auto_brightness_changed_event_channel;

    screen_brightness_linux::AutoBrightness *auto_brightness;

    guint brightness_poll_source_id;

    gboolean system_brightness_stream_listening;

    gboolean application_brightness_stream_listening;

    gboolean auto_brightness_stream_listening;

    gdouble system_brightness_;

    gdouble application_brightness_;

    gboolean is_auto_reset_;

    gboolean is_animate_;

    gboolean is_paused;

    GtkWidget *toplevel_window;

    gulong is_active_handler_id;

    gulong window_state_handler_id;

    gulong destroy_handler_id;
};

G_DEFINE_TYPE(ScreenBrightnessLinuxPlugin, screen_brightness_linux_plugin, g_object_get_type()
)

// Forward declarations for the method handlers dispatched below.
static void screen_brightness_linux_plugin_handle_get_system_screen_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_set_system_screen_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_get_application_screen_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_set_application_screen_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_reset_application_screen_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_has_application_screen_brightness_changed_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_is_auto_reset_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_set_auto_reset_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_is_animate_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_set_animate_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_can_change_system_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_is_auto_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_set_auto_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call);
static void screen_brightness_linux_plugin_handle_auto_brightness_changed(
        ScreenBrightnessLinuxPlugin *self, gboolean is_auto_brightness);

// Called when a method call is received from Flutter.
static void screen_brightness_linux_plugin_handle_method_call(
        ScreenBrightnessLinuxPlugin *self,
        FlMethodCall *method_call) {
    const gchar *method = fl_method_call_get_name(method_call);

    if (strcmp(method, "getSystemScreenBrightness") == 0) {
        screen_brightness_linux_plugin_handle_get_system_screen_brightness_method_call(self,
                                                                                        method_call);
        return;
    }

    if (strcmp(method, "setSystemScreenBrightness") == 0) {
        screen_brightness_linux_plugin_handle_set_system_screen_brightness_method_call(self,
                                                                                        method_call);
        return;
    }

    if (strcmp(method, "getApplicationScreenBrightness") == 0) {
        screen_brightness_linux_plugin_handle_get_application_screen_brightness_method_call(self,
                                                                                             method_call);
        return;
    }

    if (strcmp(method, "setApplicationScreenBrightness") == 0) {
        screen_brightness_linux_plugin_handle_set_application_screen_brightness_method_call(self,
                                                                                             method_call);
        return;
    }

    if (strcmp(method, "resetApplicationScreenBrightness") == 0) {
        screen_brightness_linux_plugin_handle_reset_application_screen_brightness_method_call(self,
                                                                                               method_call);
        return;
    }

    if (strcmp(method, "hasApplicationScreenBrightnessChanged") == 0) {
        screen_brightness_linux_plugin_handle_has_application_screen_brightness_changed_method_call(
                self, method_call);
        return;
    }

    if (strcmp(method, "isAutoReset") == 0) {
        screen_brightness_linux_plugin_handle_is_auto_reset_method_call(self, method_call);
        return;
    }

    if (strcmp(method, "setAutoReset") == 0) {
        screen_brightness_linux_plugin_handle_set_auto_reset_method_call(self, method_call);
        return;
    }

    if (strcmp(method, "isAnimate") == 0) {
        screen_brightness_linux_plugin_handle_is_animate_method_call(self, method_call);
        return;
    }

    if (strcmp(method, "setAnimate") == 0) {
        screen_brightness_linux_plugin_handle_set_animate_method_call(self, method_call);
        return;
    }

    if (strcmp(method, "isAutoBrightness") == 0) {
        screen_brightness_linux_plugin_handle_is_auto_brightness_method_call(self, method_call);
        return;
    }

    if (strcmp(method, "setAutoBrightness") == 0) {
        screen_brightness_linux_plugin_handle_set_auto_brightness_method_call(self, method_call);
        return;
    }

    if (strcmp(method, "canChangeSystemBrightness") == 0) {
        screen_brightness_linux_plugin_handle_can_change_system_brightness_method_call(self,
                                                                                        method_call);
        return;
    }

    g_autoptr(FlMethodResponse) response =
            FL_METHOD_RESPONSE(fl_method_not_implemented_response_new());
    fl_method_call_respond(method_call, response, nullptr);
}

static gboolean screen_brightness_linux_plugin_get_brightness(double &minimum_brightness,
                                                             double &maximum_brightness,
                                                             double &current_brightness) {
    gchar *device_name = nullptr;
    const gboolean found = screen_brightness_linux::ReadBrightness(
            minimum_brightness, maximum_brightness, current_brightness, &device_name);
    g_free(device_name);
    return found;
}

static gboolean screen_brightness_linux_plugin_set_brightness(double brightness) {
    return screen_brightness_linux::WriteBrightness(brightness) ? TRUE : FALSE;
}

static double screen_brightness_linux_plugin_brightness_percentage(double minimum_brightness,
                                                                  double maximum_brightness,
                                                                  double brightness) {
    return screen_brightness_linux::BrightnessPercentage(minimum_brightness, maximum_brightness,
                                                         brightness);
}

static double screen_brightness_linux_plugin_clamp_brightness(double brightness) {
    if (std::isnan(brightness)) {
        return 0;
    }
    return std::min(std::max(brightness, 0.0), 1.0);
}

static void
screen_brightness_linux_plugin_handle_system_screen_brightness_changed(ScreenBrightnessLinuxPlugin *self,
                                                                       double brightness) {
    if (self->system_screen_brightness_changed_event_channel == nullptr ||
        !self->system_brightness_stream_listening) {
        return;
    }

    g_autoptr(FlValue) value = fl_value_new_float(brightness);
    g_autoptr(GError) error = nullptr;
    if (!fl_event_channel_send(self->system_screen_brightness_changed_event_channel, value,
                               nullptr, &error)) {
        g_warning("Failed to send system brightness event: %s",
                  error != nullptr ? error->message : "unknown error");
    }
}

static void
screen_brightness_linux_plugin_handle_application_screen_brightness_changed(ScreenBrightnessLinuxPlugin *self,
                                                                             double brightness) {
    if (self->application_screen_brightness_changed_event_channel == nullptr ||
        !self->application_brightness_stream_listening) {
        return;
    }

    g_autoptr(FlValue) value = fl_value_new_float(brightness);
    g_autoptr(GError) error = nullptr;
    if (!fl_event_channel_send(self->application_screen_brightness_changed_event_channel, value,
                               nullptr, &error)) {
        g_warning("Failed to send application brightness event: %s",
                  error != nullptr ? error->message : "unknown error");
    }
}

static void screen_brightness_linux_plugin_sync_system_brightness(
        ScreenBrightnessLinuxPlugin *self) {
    double minimum_brightness = -1;
    double maximum_brightness = -1;
    double current_brightness = -1;
    if (!screen_brightness_linux_plugin_get_brightness(minimum_brightness, maximum_brightness,
                                                       current_brightness)) {
        return;
    }

    const double brightness = screen_brightness_linux_plugin_brightness_percentage(
            minimum_brightness, maximum_brightness, current_brightness);
    const gboolean changed = self->system_brightness_ == -1 ||
                             std::fabs(brightness - self->system_brightness_) >= 0.001;
    self->system_brightness_ = brightness;
    if (!changed) {
        return;
    }

    screen_brightness_linux_plugin_handle_system_screen_brightness_changed(self, brightness);
    if (self->application_brightness_ == -1) {
        screen_brightness_linux_plugin_handle_application_screen_brightness_changed(self, brightness);
    }
}

// Live brightness change detection. While at least one of the brightness event
// channels is listened to, poll the hardware and emit on external changes
// (brightness keys, desktop settings, other applications).
static gboolean screen_brightness_linux_plugin_poll_brightness(gpointer user_data) {
    ScreenBrightnessLinuxPlugin *self = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);

    // While focused with an active application override the plugin owns the
    // hardware, so external changes are ignored to keep the system restore
    // value intact. Once paused, hardware holds system brightness again.
    if (!self->is_paused && self->application_brightness_ != -1) {
        return G_SOURCE_CONTINUE;
    }

    screen_brightness_linux_plugin_sync_system_brightness(self);
    return G_SOURCE_CONTINUE;
}

static void screen_brightness_linux_plugin_update_brightness_poll(ScreenBrightnessLinuxPlugin *self) {
    const gboolean should_poll = self->system_brightness_stream_listening ||
                                 self->application_brightness_stream_listening;
    if (should_poll && self->brightness_poll_source_id == 0) {
        self->brightness_poll_source_id =
                g_timeout_add(1000, screen_brightness_linux_plugin_poll_brightness, self);
    } else if (!should_poll && self->brightness_poll_source_id != 0) {
        g_source_remove(self->brightness_poll_source_id);
        self->brightness_poll_source_id = 0;
    }
}

// Restores the system brightness when the application leaves the foreground.
static void screen_brightness_linux_plugin_on_application_pause(ScreenBrightnessLinuxPlugin *self) {
    if (self->is_paused) {
        return;
    }

    if (self->application_brightness_ != -1 && self->system_brightness_ != -1) {
        if (!screen_brightness_linux_plugin_set_brightness(self->system_brightness_)) {
            g_warning("Failed to restore the system brightness");
            return;
        }
    }

    self->is_paused = TRUE;
}

// Re-reads the system brightness and re-applies the application override, if any.
static void screen_brightness_linux_plugin_on_application_resume(ScreenBrightnessLinuxPlugin *self) {
    if (!self->is_paused) {
        return;
    }
    self->is_paused = FALSE;

    screen_brightness_linux_plugin_sync_system_brightness(self);
    if (self->application_brightness_ == -1) {
        return;
    }

    if (!screen_brightness_linux_plugin_set_brightness(self->application_brightness_)) {
        g_warning("Failed to re-apply the application brightness");
    }
}

static void
screen_brightness_linux_plugin_handle_get_system_screen_brightness_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                                FlMethodCall *method_call) {
    if (self->application_brightness_ == -1) {
        double minimum_brightness = -1;
        double maximum_brightness = -1;
        double current_brightness = -1;
        if (screen_brightness_linux_plugin_get_brightness(
                minimum_brightness, maximum_brightness, current_brightness)) {
            const double live_brightness = screen_brightness_linux_plugin_brightness_percentage(
                    minimum_brightness, maximum_brightness, current_brightness);
            if (self->system_brightness_ == -1) {
                self->system_brightness_ = live_brightness;
            }
            g_autoptr(FlValue) result = fl_value_new_float(live_brightness);
            fl_method_call_respond_success(method_call, result, nullptr);
            return;
        }
    }

    if (self->system_brightness_ == -1) {
        fl_method_call_respond_error(method_call, "-11",
                                     "Could not found system screen brightness value", nullptr,
                                     nullptr);
        return;
    }

    g_autoptr(FlValue) result = fl_value_new_float(self->system_brightness_);
    fl_method_call_respond_success(method_call, result, nullptr);
}

static void
screen_brightness_linux_plugin_handle_set_system_screen_brightness_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                                FlMethodCall *method_call) {
    FlValue *args = fl_method_call_get_args(method_call);
    if (args == nullptr || fl_value_get_type(args) != FL_VALUE_TYPE_MAP) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null brightness",
                                     nullptr, nullptr);
        return;
    }

    FlValue *brightness_value = fl_value_lookup_string(args, "brightness");
    if (brightness_value == nullptr ||
        fl_value_get_type(brightness_value) != FL_VALUE_TYPE_FLOAT) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null brightness",
                                     nullptr, nullptr);
        return;
    }

    const double raw_brightness = fl_value_get_float(brightness_value);
    if (std::isnan(raw_brightness)) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null brightness",
                                     nullptr, nullptr);
        return;
    }
    const double brightness = screen_brightness_linux_plugin_clamp_brightness(raw_brightness);

    // While an application override is active the plugin owns the hardware and
    // only the cached system value changes.
    if (self->application_brightness_ == -1) {
        if (!screen_brightness_linux_plugin_set_brightness(brightness)) {
            fl_method_call_respond_error(method_call, "-1",
                                         "Unable to change system screen brightness", nullptr,
                                         nullptr);
            return;
        }
    }

    self->system_brightness_ = brightness;
    screen_brightness_linux_plugin_handle_system_screen_brightness_changed(self, brightness);
    if (self->application_brightness_ == -1) {
        screen_brightness_linux_plugin_handle_application_screen_brightness_changed(self, brightness);
    }
    fl_method_call_respond_success(method_call, nullptr, nullptr);
}

static void
screen_brightness_linux_plugin_handle_get_application_screen_brightness_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                                     FlMethodCall *method_call) {
    double minimum_brightness = -1;
    double maximum_brightness = -1;
    double current_brightness = -1;

    if (!screen_brightness_linux_plugin_get_brightness(minimum_brightness, maximum_brightness,
                                                       current_brightness)) {
        fl_method_call_respond_error(method_call, "-11",
                                     "Could not found application screen brightness", nullptr,
                                     nullptr);
        return;
    }

    const double brightness_percentage = screen_brightness_linux_plugin_brightness_percentage(
            minimum_brightness, maximum_brightness, current_brightness);

    g_autoptr(FlValue) result = fl_value_new_float(brightness_percentage);
    fl_method_call_respond_success(method_call, result, nullptr);
}

static void
screen_brightness_linux_plugin_handle_set_application_screen_brightness_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                                     FlMethodCall *method_call) {
    FlValue *args = fl_method_call_get_args(method_call);
    if (args == nullptr || fl_value_get_type(args) != FL_VALUE_TYPE_MAP) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null brightness",
                                     nullptr, nullptr);
        return;
    }

    FlValue *brightness_value = fl_value_lookup_string(args, "brightness");
    if (brightness_value == nullptr ||
        fl_value_get_type(brightness_value) != FL_VALUE_TYPE_FLOAT) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null brightness",
                                     nullptr, nullptr);
        return;
    }

    const double raw_brightness = fl_value_get_float(brightness_value);
    if (std::isnan(raw_brightness)) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null brightness",
                                     nullptr, nullptr);
        return;
    }

    // Capture the current hardware brightness before applying the first
    // override so external changes made while focused are not lost on reset.
    if (self->application_brightness_ == -1) {
        double minimum_brightness = -1;
        double maximum_brightness = -1;
        double current_brightness = -1;
        if (screen_brightness_linux_plugin_get_brightness(
                minimum_brightness, maximum_brightness, current_brightness)) {
            self->system_brightness_ = screen_brightness_linux_plugin_brightness_percentage(
                    minimum_brightness, maximum_brightness, current_brightness);
        }
    }

    const double brightness = screen_brightness_linux_plugin_clamp_brightness(raw_brightness);

    if (!screen_brightness_linux_plugin_set_brightness(brightness)) {
        fl_method_call_respond_error(method_call, "-1",
                                     "Unable to change application screen brightness", nullptr,
                                     nullptr);
        return;
    }

    self->application_brightness_ = brightness;
    self->is_paused = FALSE;
    screen_brightness_linux_plugin_handle_application_screen_brightness_changed(self, brightness);
    fl_method_call_respond_success(method_call, nullptr, nullptr);
}

static void
screen_brightness_linux_plugin_handle_reset_application_screen_brightness_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                                       FlMethodCall *method_call) {
    if (self->application_brightness_ == -1) {
        double current_brightness = self->system_brightness_;
        double minimum_brightness = -1;
        double maximum_brightness = -1;
        double raw_brightness = -1;
        if (screen_brightness_linux_plugin_get_brightness(
                minimum_brightness, maximum_brightness, raw_brightness)) {
            current_brightness = screen_brightness_linux_plugin_brightness_percentage(
                    minimum_brightness, maximum_brightness, raw_brightness);
        }
        if (current_brightness != -1) {
            screen_brightness_linux_plugin_handle_application_screen_brightness_changed(
                    self, current_brightness);
        }
        fl_method_call_respond_success(method_call, nullptr, nullptr);
        return;
    }

    if (self->system_brightness_ == -1) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null brightness",
                                     nullptr, nullptr);
        return;
    }

    if (!screen_brightness_linux_plugin_set_brightness(self->system_brightness_)) {
        fl_method_call_respond_error(method_call, "-1",
                                     "Unable to reset application screen brightness", nullptr,
                                     nullptr);
        return;
    }

    self->application_brightness_ = -1;
    screen_brightness_linux_plugin_handle_application_screen_brightness_changed(
            self, self->system_brightness_);
    fl_method_call_respond_success(method_call, nullptr, nullptr);
}

static void
screen_brightness_linux_plugin_handle_has_application_screen_brightness_changed_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                                             FlMethodCall *method_call) {
    g_autoptr(FlValue) result = fl_value_new_bool(self->application_brightness_ != -1);
    fl_method_call_respond_success(method_call, result, nullptr);
}

static void screen_brightness_linux_plugin_handle_is_auto_reset_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                             FlMethodCall *method_call) {
    g_autoptr(FlValue) result = fl_value_new_bool(self->is_auto_reset_);
    fl_method_call_respond_success(method_call, result, nullptr);
}

static void screen_brightness_linux_plugin_handle_set_auto_reset_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                              FlMethodCall *method_call) {
    FlValue *args = fl_method_call_get_args(method_call);
    if (args == nullptr || fl_value_get_type(args) != FL_VALUE_TYPE_MAP) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null isAutoReset",
                                     nullptr, nullptr);
        return;
    }

    FlValue *isAutoResetValue = fl_value_lookup_string(args, "isAutoReset");
    if (isAutoResetValue == nullptr ||
        fl_value_get_type(isAutoResetValue) != FL_VALUE_TYPE_BOOL) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null isAutoReset",
                                     nullptr, nullptr);
        return;
    }

    self->is_auto_reset_ = fl_value_get_bool(isAutoResetValue);
    fl_method_call_respond_success(method_call, nullptr, nullptr);
}

static void screen_brightness_linux_plugin_handle_is_animate_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                          FlMethodCall *method_call) {
    g_autoptr(FlValue) result = fl_value_new_bool(self->is_animate_);
    fl_method_call_respond_success(method_call, result, nullptr);
}

static void screen_brightness_linux_plugin_handle_set_animate_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                           FlMethodCall *method_call) {
    FlValue *args = fl_method_call_get_args(method_call);
    if (args == nullptr || fl_value_get_type(args) != FL_VALUE_TYPE_MAP) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null isAnimate",
                                     nullptr, nullptr);
        return;
    }

    FlValue *isAnimateValue = fl_value_lookup_string(args, "isAnimate");
    if (isAnimateValue == nullptr ||
        fl_value_get_type(isAnimateValue) != FL_VALUE_TYPE_BOOL) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null isAnimate",
                                     nullptr, nullptr);
        return;
    }

    self->is_animate_ = fl_value_get_bool(isAnimateValue);
    fl_method_call_respond_success(method_call, nullptr, nullptr);
}

static void screen_brightness_linux_plugin_handle_can_change_system_brightness_method_call(ScreenBrightnessLinuxPlugin *self,
                                                                                            FlMethodCall *method_call) {
    (void)self;
    g_autoptr(FlValue) result =
            fl_value_new_bool(screen_brightness_linux::CanChangeBrightness());
    fl_method_call_respond_success(method_call, result, nullptr);
}

static void screen_brightness_linux_plugin_handle_auto_brightness_changed(ScreenBrightnessLinuxPlugin *self,
                                                                          gboolean is_auto_brightness) {
    if (self->auto_brightness_changed_event_channel == nullptr ||
        !self->auto_brightness_stream_listening) {
        return;
    }

    g_autoptr(FlValue) value = fl_value_new_bool(is_auto_brightness != FALSE);
    g_autoptr(GError) error = nullptr;
    if (!fl_event_channel_send(self->auto_brightness_changed_event_channel, value, nullptr,
                               &error)) {
        g_warning("Failed to send auto brightness event: %s",
                  error != nullptr ? error->message : "unknown error");
    }
}

static void screen_brightness_linux_plugin_handle_is_auto_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call) {
    // null indicates the desktop does not expose this setting.
    g_autoptr(FlValue) result = nullptr;

    if (self->auto_brightness != nullptr && self->auto_brightness->IsSupported()) {
        bool is_auto_brightness = false;
        if (self->auto_brightness->Get(is_auto_brightness)) {
            result = fl_value_new_bool(is_auto_brightness);
        }
    }

    if (result == nullptr) {
        result = fl_value_new_null();
    }
    fl_method_call_respond_success(method_call, result, nullptr);
}

static void screen_brightness_linux_plugin_handle_set_auto_brightness_method_call(
        ScreenBrightnessLinuxPlugin *self, FlMethodCall *method_call) {
    FlValue *args = fl_method_call_get_args(method_call);
    if (args == nullptr || fl_value_get_type(args) != FL_VALUE_TYPE_MAP) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null isAutoBrightness",
                                     nullptr, nullptr);
        return;
    }

    FlValue *is_auto_brightness_value = fl_value_lookup_string(args, "isAutoBrightness");
    if (is_auto_brightness_value == nullptr ||
        fl_value_get_type(is_auto_brightness_value) != FL_VALUE_TYPE_BOOL) {
        fl_method_call_respond_error(method_call, "-2", "Unexpected error on null isAutoBrightness",
                                     nullptr, nullptr);
        return;
    }

    const gboolean is_auto_brightness = fl_value_get_bool(is_auto_brightness_value);
    if (self->auto_brightness == nullptr || !self->auto_brightness->IsSupported() ||
        !self->auto_brightness->Set(is_auto_brightness != FALSE)) {
        fl_method_call_respond_error(method_call, "-1", "Unable to change auto brightness mode",
                                     nullptr, nullptr);
        return;
    }

    fl_method_call_respond_success(method_call, nullptr, nullptr);
}

// Losing the toplevel's "is-active" state is treated as the application leaving
// the foreground - the same thing the Windows implementation does on
// WM_ACTIVATEAPP - so alt-tabbing or opening a system dialog restores the system
// brightness until the window is focused again.
static void on_toplevel_notify_is_active(GObject *object, GParamSpec *pspec, gpointer user_data) {
    ScreenBrightnessLinuxPlugin *self = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);

    gboolean is_active;
    g_object_get(object, "is-active", &is_active, NULL);
    if (is_active) {
        // Always pair any prior pause with a resume, even if is_auto_reset_
        // was disabled while inactive. When not paused and no app override is
        // active, still refresh system brightness from hardware.
        if (self->is_paused) {
            screen_brightness_linux_plugin_on_application_resume(self);
        } else if (self->application_brightness_ == -1) {
            screen_brightness_linux_plugin_sync_system_brightness(self);
        }
    } else if (self->is_auto_reset_) {
        screen_brightness_linux_plugin_on_application_pause(self);
    }
}

static gboolean on_toplevel_window_state_event(GtkWidget *widget, GdkEventWindowState *event,
                                               gpointer user_data) {
    ScreenBrightnessLinuxPlugin *self = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);

    if (event->changed_mask & GDK_WINDOW_STATE_ICONIFIED) {
        if (event->new_window_state & GDK_WINDOW_STATE_ICONIFIED) {
            if (self->is_auto_reset_) {
                screen_brightness_linux_plugin_on_application_pause(self);
            }
        } else {
            if (self->is_paused) {
                screen_brightness_linux_plugin_on_application_resume(self);
            } else if (self->application_brightness_ == -1) {
                screen_brightness_linux_plugin_sync_system_brightness(self);
            }
        }
    }
    return FALSE;
}

static void on_toplevel_destroy(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    ScreenBrightnessLinuxPlugin *self = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);
    screen_brightness_linux_plugin_on_application_pause(self);
}

static void screen_brightness_linux_plugin_dispose(GObject *object) {
    ScreenBrightnessLinuxPlugin *self = SCREEN_BRIGHTNESS_LINUX_PLUGIN(object);

    // Always restore system brightness when the application closes, matching
    // iOS/macOS/Windows even when auto-reset on focus loss is disabled.
    screen_brightness_linux_plugin_on_application_pause(self);

    if (self->brightness_poll_source_id != 0) {
        g_source_remove(self->brightness_poll_source_id);
        self->brightness_poll_source_id = 0;
    }

    // The weak pointer is cleared when the window is destroyed, so the handler
    // ids and the pointer are always valid here even if the window went away
    // before the plugin did.
    if (self->toplevel_window != nullptr) {
        if (self->is_active_handler_id > 0) {
            g_signal_handler_disconnect(self->toplevel_window, self->is_active_handler_id);
            self->is_active_handler_id = 0;
        }
        if (self->window_state_handler_id > 0) {
            g_signal_handler_disconnect(self->toplevel_window, self->window_state_handler_id);
            self->window_state_handler_id = 0;
        }
        if (self->destroy_handler_id > 0) {
            g_signal_handler_disconnect(self->toplevel_window, self->destroy_handler_id);
            self->destroy_handler_id = 0;
        }
        g_object_remove_weak_pointer(G_OBJECT(self->toplevel_window),
                                     reinterpret_cast<gpointer *>(&self->toplevel_window));
        self->toplevel_window = nullptr;
    }

    if (self->system_screen_brightness_changed_event_channel != nullptr) {
        g_object_remove_weak_pointer(
                G_OBJECT(self->system_screen_brightness_changed_event_channel),
                reinterpret_cast<gpointer *>(&self->system_screen_brightness_changed_event_channel));
        self->system_screen_brightness_changed_event_channel = nullptr;
    }
    if (self->application_screen_brightness_changed_event_channel != nullptr) {
        g_object_remove_weak_pointer(
                G_OBJECT(self->application_screen_brightness_changed_event_channel),
                reinterpret_cast<gpointer *>(&self->application_screen_brightness_changed_event_channel));
        self->application_screen_brightness_changed_event_channel = nullptr;
    }
    if (self->auto_brightness_changed_event_channel != nullptr) {
        g_object_remove_weak_pointer(
                G_OBJECT(self->auto_brightness_changed_event_channel),
                reinterpret_cast<gpointer *>(&self->auto_brightness_changed_event_channel));
        self->auto_brightness_changed_event_channel = nullptr;
    }

    delete self->auto_brightness;
    self->auto_brightness = nullptr;

    G_OBJECT_CLASS(screen_brightness_linux_plugin_parent_class)->dispose(object);
}

static void screen_brightness_linux_plugin_class_init(ScreenBrightnessLinuxPluginClass *klass) {
    G_OBJECT_CLASS(klass)->dispose = screen_brightness_linux_plugin_dispose;
}

static void screen_brightness_linux_plugin_init(ScreenBrightnessLinuxPlugin *self) {
    self->system_brightness_ = -1;
    self->application_brightness_ = -1;
    self->is_auto_reset_ = TRUE;
    self->is_animate_ = TRUE;
}

static void method_call_cb(FlMethodChannel *channel, FlMethodCall *method_call,
                           gpointer user_data) {
    ScreenBrightnessLinuxPlugin *plugin = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);
    screen_brightness_linux_plugin_handle_method_call(plugin, method_call);
}

void screen_brightness_linux_plugin_register_with_registrar(FlPluginRegistrar *registrar) {
    ScreenBrightnessLinuxPlugin *self = SCREEN_BRIGHTNESS_LINUX_PLUGIN(
            g_object_new(screen_brightness_linux_plugin_get_type(), nullptr));

    double minimum_brightness = -1;
    double maximum_brightness = -1;
    double current_brightness = -1;
    if (screen_brightness_linux_plugin_get_brightness(minimum_brightness, maximum_brightness,
                                                      current_brightness)) {
        self->system_brightness_ = screen_brightness_linux_plugin_brightness_percentage(
                minimum_brightness, maximum_brightness, current_brightness);
    }

    self->auto_brightness = new screen_brightness_linux::AutoBrightness();
    self->auto_brightness->SetOnChanged([self](bool is_auto_brightness) {
        screen_brightness_linux_plugin_handle_auto_brightness_changed(self,
                                                                     is_auto_brightness ? TRUE : FALSE);
    });

    g_autoptr(FlStandardMethodCodec)
    codec = fl_standard_method_codec_new();
    g_autoptr(FlMethodChannel) method_channel =
            fl_method_channel_new(fl_plugin_registrar_get_messenger(registrar),
                                  "github.com/aaassseee/screen_brightness",
                                  FL_METHOD_CODEC(codec));
    fl_method_channel_set_method_call_handler(method_channel, method_call_cb,
                                              g_object_ref(self),
                                              g_object_unref);

    g_autoptr(FlEventChannel) system_event_channel = fl_event_channel_new(
            fl_plugin_registrar_get_messenger(registrar),
            "github.com/aaassseee/screen_brightness/system_brightness_changed",
            FL_METHOD_CODEC(codec));
    self->system_screen_brightness_changed_event_channel = system_event_channel;
    g_object_add_weak_pointer(
            G_OBJECT(system_event_channel),
            reinterpret_cast<gpointer *>(&self->system_screen_brightness_changed_event_channel));
    fl_event_channel_set_stream_handlers(
            system_event_channel,
            [](FlEventChannel *, FlValue *, gpointer user_data) -> FlMethodErrorResponse * {
                ScreenBrightnessLinuxPlugin *plugin = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);
                plugin->system_brightness_stream_listening = TRUE;
                screen_brightness_linux_plugin_update_brightness_poll(plugin);
                return nullptr;
            },
            [](FlEventChannel *, FlValue *, gpointer user_data) -> FlMethodErrorResponse * {
                ScreenBrightnessLinuxPlugin *plugin = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);
                plugin->system_brightness_stream_listening = FALSE;
                screen_brightness_linux_plugin_update_brightness_poll(plugin);
                return nullptr;
            },
            g_object_ref(self), g_object_unref);

    g_autoptr(FlEventChannel) application_event_channel = fl_event_channel_new(
            fl_plugin_registrar_get_messenger(registrar),
            "github.com/aaassseee/screen_brightness/application_brightness_changed",
            FL_METHOD_CODEC(codec));
    self->application_screen_brightness_changed_event_channel = application_event_channel;
    g_object_add_weak_pointer(
            G_OBJECT(application_event_channel),
            reinterpret_cast<gpointer *>(&self->application_screen_brightness_changed_event_channel));
    fl_event_channel_set_stream_handlers(
            application_event_channel,
            [](FlEventChannel *, FlValue *, gpointer user_data) -> FlMethodErrorResponse * {
                ScreenBrightnessLinuxPlugin *plugin = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);
                plugin->application_brightness_stream_listening = TRUE;
                screen_brightness_linux_plugin_update_brightness_poll(plugin);
                return nullptr;
            },
            [](FlEventChannel *, FlValue *, gpointer user_data) -> FlMethodErrorResponse * {
                ScreenBrightnessLinuxPlugin *plugin = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);
                plugin->application_brightness_stream_listening = FALSE;
                screen_brightness_linux_plugin_update_brightness_poll(plugin);
                return nullptr;
            },
            g_object_ref(self), g_object_unref);

    g_autoptr(FlEventChannel) auto_event_channel = fl_event_channel_new(
            fl_plugin_registrar_get_messenger(registrar),
            "github.com/aaassseee/screen_brightness/auto_brightness_changed",
            FL_METHOD_CODEC(codec));
    self->auto_brightness_changed_event_channel = auto_event_channel;
    g_object_add_weak_pointer(
            G_OBJECT(auto_event_channel),
            reinterpret_cast<gpointer *>(&self->auto_brightness_changed_event_channel));
    fl_event_channel_set_stream_handlers(
            auto_event_channel,
            [](FlEventChannel *, FlValue *, gpointer user_data) -> FlMethodErrorResponse * {
                ScreenBrightnessLinuxPlugin *plugin = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);
                plugin->auto_brightness_stream_listening = TRUE;
                return nullptr;
            },
            [](FlEventChannel *, FlValue *,
               gpointer user_data) -> FlMethodErrorResponse * {
                ScreenBrightnessLinuxPlugin *plugin = SCREEN_BRIGHTNESS_LINUX_PLUGIN(user_data);
                plugin->auto_brightness_stream_listening = FALSE;
                return nullptr;
            },
            g_object_ref(self), g_object_unref);

    // Connect to the toplevel window signals that drive the auto reset.
    // g_signal_connect_object() disconnects automatically if the plugin is
    // finalized before the window, and the weak pointer keeps |toplevel_window|
    // from dangling when the window is destroyed first.
    GtkWidget *view = GTK_WIDGET(fl_plugin_registrar_get_view(registrar));
    if (view != nullptr) {
        GtkWidget *toplevel = gtk_widget_get_toplevel(view);
        if (GTK_IS_WINDOW(toplevel)) {
            self->toplevel_window = toplevel;
            g_object_add_weak_pointer(G_OBJECT(toplevel),
                                      reinterpret_cast<gpointer *>(&self->toplevel_window));
            self->is_active_handler_id = g_signal_connect_object(
                    toplevel, "notify::is-active", G_CALLBACK(on_toplevel_notify_is_active), self,
                    static_cast<GConnectFlags>(0));
            self->window_state_handler_id = g_signal_connect_object(
                    toplevel, "window-state-event", G_CALLBACK(on_toplevel_window_state_event),
                    self, static_cast<GConnectFlags>(0));
            self->destroy_handler_id = g_signal_connect_object(
                    toplevel, "destroy", G_CALLBACK(on_toplevel_destroy), self,
                    static_cast<GConnectFlags>(0));
        }
    }

    g_object_unref(self);
}
