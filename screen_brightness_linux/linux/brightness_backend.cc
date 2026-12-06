#include "brightness_backend.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <fcntl.h>
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace screen_brightness_linux {
namespace {

constexpr char kBacklightSysfsRoot[] = "/sys/class/backlight";

// A backlight device discovered through sysfs.
struct SysfsBacklight {
  gchar* name = nullptr;
  double maximum = 0;
  double current = 0;
};

bool ReadDoubleFromFile(const gchar* path, double& value) {
  gchar* contents = nullptr;
  if (!g_file_get_contents(path, &contents, nullptr, nullptr)) {
    return false;
  }

  g_strstrip(contents);
  if (contents[0] == '\0') {
    g_free(contents);
    return false;
  }

  gchar* end = nullptr;
  const double parsed = g_ascii_strtod(contents, &end);
  const bool parsed_ok = end != nullptr && end != contents;
  g_free(contents);
  if (!parsed_ok) {
    return false;
  }

  value = parsed;
  return true;
}

gchar* ReadTrimmedFile(const gchar* path) {
  gchar* contents = nullptr;
  if (!g_file_get_contents(path, &contents, nullptr, nullptr)) {
    return nullptr;
  }
  g_strstrip(contents);
  return contents;
}

// Higher score means the device is preferred when several backlight devices
// exist. Firmware/platform backlights behave better than raw ones.
int BacklightTypeScore(const gchar* type) {
  if (type == nullptr) {
    return 0;
  }
  if (g_strcmp0(type, "firmware") == 0) {
    return 3;
  }
  if (g_strcmp0(type, "platform") == 0) {
    return 2;
  }
  if (g_strcmp0(type, "raw") == 0) {
    return 1;
  }
  return 0;
}

bool FindSysfsBacklight(SysfsBacklight& backlight) {
  GDir* directory = g_dir_open(kBacklightSysfsRoot, 0, nullptr);
  if (directory == nullptr) {
    return false;
  }

  gchar* best_name = nullptr;
  double best_maximum = 0;
  double best_current = 0;
  int best_score = -1;

  const gchar* entry = nullptr;
  while ((entry = g_dir_read_name(directory)) != nullptr) {
    gchar* device_directory = g_build_filename(kBacklightSysfsRoot, entry, nullptr);

    gchar* maximum_path =
        g_build_filename(device_directory, "max_brightness", nullptr);
    double maximum = 0;
    const bool has_maximum =
        ReadDoubleFromFile(maximum_path, maximum) && maximum > 0;
    g_free(maximum_path);

    if (has_maximum) {
      gchar* brightness_path =
          g_build_filename(device_directory, "brightness", nullptr);
      double current = 0;
      if (!ReadDoubleFromFile(brightness_path, current)) {
        gchar* actual_path =
            g_build_filename(device_directory, "actual_brightness", nullptr);
        ReadDoubleFromFile(actual_path, current);
        g_free(actual_path);
      }
      g_free(brightness_path);

      gchar* type_path = g_build_filename(device_directory, "type", nullptr);
      gchar* type = ReadTrimmedFile(type_path);
      g_free(type_path);
      const int score = BacklightTypeScore(type);
      g_free(type);

      if (score > best_score) {
        g_free(best_name);
        best_name = g_strdup(entry);
        best_maximum = maximum;
        best_current = current;
        best_score = score;
      }
    }

    g_free(device_directory);
  }

  g_dir_close(directory);

  if (best_name == nullptr) {
    return false;
  }

  backlight.name = best_name;
  backlight.maximum = best_maximum;
  backlight.current = best_current;
  return true;
}

bool WriteTextToFile(const gchar* path, const gchar* text) {
  const int descriptor = g_open(path, O_WRONLY | O_TRUNC, 0);
  if (descriptor < 0) {
    return false;
  }

  const size_t length = std::strlen(text);
  const ssize_t written = write(descriptor, text, length);
  close(descriptor);
  return written >= 0 && static_cast<size_t>(written) == length;
}

bool WriteSysfsBrightness(const SysfsBacklight& backlight, double percentage) {
  if (backlight.name == nullptr || backlight.maximum <= 0) {
    return false;
  }

  const long value = static_cast<long>(lround(percentage * backlight.maximum));
  gchar* path =
      g_build_filename(kBacklightSysfsRoot, backlight.name, "brightness", nullptr);
  gchar* text = g_strdup_printf("%ld\n", value);
  const bool written = WriteTextToFile(path, text);
  g_free(text);
  g_free(path);
  return written;
}

bool WriteLogindBrightness(const SysfsBacklight& backlight, double percentage) {
  if (backlight.name == nullptr || backlight.maximum <= 0) {
    return false;
  }

  GError* error = nullptr;
  GDBusConnection* connection = g_bus_get_sync(G_BUS_TYPE_SYSTEM, nullptr, &error);
  if (connection == nullptr) {
    if (error != nullptr) {
      g_error_free(error);
    }
    return false;
  }

  const guint32 brightness_value =
      static_cast<guint32>(lround(percentage * backlight.maximum));

  g_autoptr(GVariant) session = g_dbus_connection_call_sync(
      connection, "org.freedesktop.login1", "/org/freedesktop/login1",
      "org.freedesktop.login1.Manager", "GetSessionByPID",
      g_variant_new("(u)", static_cast<guint32>(getpid())), G_VARIANT_TYPE("(o)"),
      G_DBUS_CALL_FLAGS_NONE, 2000, nullptr, &error);

  bool applied = false;
  if (session == nullptr) {
    if (error != nullptr) {
      g_error_free(error);
      error = nullptr;
    }
  } else {
    const gchar* session_path = nullptr;
    g_variant_get(session, "(&o)", &session_path);

    g_autoptr(GVariant) result = g_dbus_connection_call_sync(
        connection, "org.freedesktop.login1", session_path,
        "org.freedesktop.login1.Session", "SetBrightness",
        g_variant_new("(ssu)", "backlight", backlight.name, brightness_value),
        nullptr, G_DBUS_CALL_FLAGS_NONE, 2000, nullptr, &error);
    applied = result != nullptr;
    if (error != nullptr) {
      g_error_free(error);
    }
  }

  g_object_unref(connection);
  return applied;
}

// Finds the first XRandR output exposing the "Backlight" property. The caller
// must keep |resources| alive while using the returned |output|.
bool FindX11Backlight(Display* display, XRRScreenResources* resources,
                      Atom backlight, RROutput& output, double& minimum,
                      double& maximum) {
  for (int i = 0; i < resources->noutput; ++i) {
    const RROutput candidate = resources->outputs[i];
    XRRPropertyInfo* info = XRRQueryOutputProperty(display, candidate, backlight);
    if (info == nullptr) {
      continue;
    }

    bool valid = false;
    if (info->num_values >= 2) {
      minimum = info->values[0];
      maximum = info->values[1];
      valid = maximum > minimum;
    }
    XFree(info);

    if (valid) {
      output = candidate;
      return true;
    }
  }
  return false;
}

bool ReadX11Brightness(double& minimum, double& maximum, double& current) {
  Display* display = XOpenDisplay(nullptr);
  if (display == nullptr) {
    return false;
  }

  const Atom backlight = XInternAtom(display, "Backlight", True);
  if (backlight == None) {
    XCloseDisplay(display);
    return false;
  }

  XRRScreenResources* resources =
      XRRGetScreenResourcesCurrent(display, RootWindow(display, 0));
  if (resources == nullptr) {
    XCloseDisplay(display);
    return false;
  }

  bool found = false;
  RROutput output = None;
  if (FindX11Backlight(display, resources, backlight, output, minimum, maximum)) {
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long items = 0;
    unsigned long bytes_after = 0;
    unsigned char* property = nullptr;
    XRRGetOutputProperty(display, output, backlight, 0, 4, False, False,
                         AnyPropertyType, &actual_type, &actual_format, &items,
                         &bytes_after, &property);
    if (property != nullptr) {
      if (items > 0) {
        current = static_cast<double>(*reinterpret_cast<long*>(property));
        found = true;
      }
      XFree(property);
    }
  }

  XRRFreeScreenResources(resources);
  XCloseDisplay(display);
  return found;
}

bool WriteX11Brightness(double percentage) {
  Display* display = XOpenDisplay(nullptr);
  if (display == nullptr) {
    return false;
  }

  const Atom backlight = XInternAtom(display, "Backlight", True);
  if (backlight == None) {
    XCloseDisplay(display);
    return false;
  }

  XRRScreenResources* resources =
      XRRGetScreenResourcesCurrent(display, RootWindow(display, 0));
  if (resources == nullptr) {
    XCloseDisplay(display);
    return false;
  }

  bool written = false;
  RROutput output = None;
  double minimum = 0;
  double maximum = 0;
  if (FindX11Backlight(display, resources, backlight, output, minimum, maximum)) {
    long value =
        static_cast<long>(lround(percentage * (maximum - minimum) + minimum));
    XRRChangeOutputProperty(display, output, backlight, XA_INTEGER, 32,
                            PropModeReplace,
                            reinterpret_cast<unsigned char*>(&value), 1);
    XFlush(display);
    XSync(display, False);
    written = true;
  }

  XRRFreeScreenResources(resources);
  XCloseDisplay(display);
  return written;
}

}  // namespace

bool ReadBrightness(double& minimum, double& maximum, double& current,
                    gchar** device_name) {
  if (device_name != nullptr) {
    *device_name = nullptr;
  }

  SysfsBacklight backlight;
  if (FindSysfsBacklight(backlight)) {
    minimum = 0;
    maximum = backlight.maximum;
    current = backlight.current;
    if (device_name != nullptr) {
      *device_name = g_strdup(backlight.name);
    }
    g_free(backlight.name);
    return true;
  }

  return ReadX11Brightness(minimum, maximum, current);
}

bool WriteBrightness(double percentage) {
  if (std::isnan(percentage)) {
    return false;
  }
  const double clamped = std::min(std::max(percentage, 0.0), 1.0);

  SysfsBacklight backlight;
  const bool has_sysfs = FindSysfsBacklight(backlight);

  bool applied = false;
  if (has_sysfs && WriteSysfsBrightness(backlight, clamped)) {
    applied = true;
  } else if (WriteX11Brightness(clamped)) {
    applied = true;
  } else if (has_sysfs && WriteLogindBrightness(backlight, clamped)) {
    applied = true;
  }

  g_free(backlight.name);
  return applied;
}

bool CanChangeBrightness() {
  SysfsBacklight backlight;
  const bool has_sysfs = FindSysfsBacklight(backlight);

  bool sysfs_writable = false;
  if (has_sysfs) {
    gchar* path =
        g_build_filename(kBacklightSysfsRoot, backlight.name, "brightness", nullptr);
    sysfs_writable = g_access(path, W_OK) == 0;
    g_free(path);
  }
  g_free(backlight.name);

  if (sysfs_writable) {
    return true;
  }

  double minimum = 0;
  double maximum = 0;
  double current = 0;
  if (ReadX11Brightness(minimum, maximum, current)) {
    return true;
  }

  // logind can change the brightness even when sysfs is not writable directly.
  GError* error = nullptr;
  GDBusConnection* connection = g_bus_get_sync(G_BUS_TYPE_SYSTEM, nullptr, &error);
  if (connection != nullptr) {
    g_object_unref(connection);
    return true;
  }
  if (error != nullptr) {
    g_error_free(error);
  }
  return false;
}

}  // namespace screen_brightness_linux


