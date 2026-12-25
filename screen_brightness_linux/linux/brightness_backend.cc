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

double BrightnessPercentage(double minimum, double maximum, double current) {
  if (!std::isfinite(minimum) || !std::isfinite(maximum) ||
      !std::isfinite(current) || maximum <= minimum) {
    return 0;
  }

  const double percentage = (current - minimum) / (maximum - minimum);
  return std::min(std::max(percentage, 0.0), 1.0);
}

long BrightnessValue(double percentage, double minimum, double maximum) {
  if (!std::isfinite(minimum) || !std::isfinite(maximum) ||
      maximum <= minimum) {
    return std::isfinite(minimum) ? static_cast<long>(minimum) : 0;
  }

  const double clamped =
      std::isnan(percentage) ? 0.0 : std::min(std::max(percentage, 0.0), 1.0);
  return static_cast<long>(std::lround(minimum + clamped * (maximum - minimum)));
}

namespace {

constexpr char kBacklightSysfsRoot[] = "/sys/class/backlight";

// A backlight device discovered through sysfs. Only the values that cannot
// change while the process runs are stored here; the current brightness is read
// by ReadSysfsCurrent().
struct SysfsBacklight {
  gchar* name = nullptr;
  double maximum = 0;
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
  const bool parsed_ok =
      end != nullptr && end != contents && *end == '\0' && std::isfinite(parsed);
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
  if (contents[0] == '\0') {
    g_free(contents);
    return nullptr;
  }
  return contents;
}

bool DiscoverSysfsBacklight(SysfsBacklight& backlight) {
  GDir* directory = g_dir_open(kBacklightSysfsRoot, 0, nullptr);
  if (directory == nullptr) {
    return false;
  }

  gchar* best_name = nullptr;
  double best_maximum = 0;
  int best_score = -1;

  const gchar* entry = nullptr;
  while ((entry = g_dir_read_name(directory)) != nullptr) {
    gchar* device_directory = g_build_filename(kBacklightSysfsRoot, entry, nullptr);

    gchar* maximum_path =
        g_build_filename(device_directory, "max_brightness", nullptr);
    double maximum = 0;
    const bool has_maximum =
        ReadDoubleFromFile(maximum_path, maximum) &&
        maximum >= kMinimumBacklightValue;
    g_free(maximum_path);

    if (has_maximum) {
      gchar* type_path = g_build_filename(device_directory, "type", nullptr);
      gchar* type = ReadTrimmedFile(type_path);
      g_free(type_path);
      const int score = BacklightTypeScore(type);
      g_free(type);

      if (score > best_score) {
        g_free(best_name);
        best_name = g_strdup(entry);
        best_maximum = maximum;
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
  return true;
}

// Sysfs backlight devices do not change while the plugin runs, so the device
// that was discovered once is cached to keep the live brightness poll cheap:
// the scan opens /sys/class/backlight and reads up to four attribute files per
// device, which otherwise happens once per poll tick.
//
// A failed *read* invalidates the cache so a hot-plugged device is picked up
// again. A failed *write* deliberately does not: the common failure is a
// permission error (EACCES) rather than a missing device, and rescanning on every
// write would be wasted work. A device that disappeared is therefore dropped by
// the next read, which the poll performs once per second while a stream is
// listened to.
//
// Every caller runs on the GTK main thread (method calls, event channel
// handlers and the brightness poll timeout), so no locking is required.
struct SysfsBacklightCache {
  gchar* name = nullptr;
  double maximum = 0;
  bool valid = false;
};

SysfsBacklightCache& GetSysfsBacklightCache() {
  static SysfsBacklightCache cache;
  return cache;
}

void InvalidateSysfsBacklightCache() {
  SysfsBacklightCache& cache = GetSysfsBacklightCache();
  g_free(cache.name);
  cache.name = nullptr;
  cache.maximum = 0;
  cache.valid = false;
}

// Resolves the sysfs device name and its maximum raw value, discovering the
// device on first use. The current brightness is deliberately not read here, so
// a caller can poll the cached device with a single file read.
bool ResolveSysfsBacklight(gchar** name, double* maximum) {
  SysfsBacklightCache& cache = GetSysfsBacklightCache();
  if (!cache.valid) {
    SysfsBacklight discovered;
    if (!DiscoverSysfsBacklight(discovered)) {
      return false;
    }
    cache.name = discovered.name;
    cache.maximum = discovered.maximum;
    cache.valid = true;
  }

  if (name != nullptr) {
    *name = g_strdup(cache.name);
  }
  if (maximum != nullptr) {
    *maximum = cache.maximum;
  }
  return true;
}

// Reads the current raw brightness of a resolved sysfs device, falling back to
// actual_brightness for drivers that only expose that file.
bool ReadSysfsCurrent(const gchar* name, double& current) {
  if (name == nullptr) {
    return false;
  }

  gchar* brightness_path =
      g_build_filename(kBacklightSysfsRoot, name, "brightness", nullptr);
  const bool read = ReadDoubleFromFile(brightness_path, current);
  g_free(brightness_path);
  if (read) {
    return true;
  }

  gchar* actual_path =
      g_build_filename(kBacklightSysfsRoot, name, "actual_brightness", nullptr);
  const bool read_actual = ReadDoubleFromFile(actual_path, current);
  g_free(actual_path);
  return read_actual;
}

bool WriteTextToFile(const gchar* path, const gchar* text) {
  const int descriptor = g_open(path, O_WRONLY, 0);
  if (descriptor < 0) {
    return false;
  }

  const size_t length = std::strlen(text);
  const ssize_t written = write(descriptor, text, length);
  close(descriptor);
  return written >= 0 && static_cast<size_t>(written) == length;
}

// Floors sysfs/logind raw values at kMinimumBacklightValue so writing 0 does
// not turn the panel completely off.
long FlooredBrightnessValue(double percentage, double maximum) {
  return std::min(
      std::max(BrightnessValue(percentage, 0, maximum), kMinimumBacklightValue),
      static_cast<long>(std::lround(maximum)));
}

bool WriteSysfsBrightness(const gchar* name, double maximum, double percentage) {
  if (name == nullptr || !std::isfinite(maximum) ||
      maximum < kMinimumBacklightValue) {
    return false;
  }

  const long value = FlooredBrightnessValue(percentage, maximum);
  gchar* path = g_build_filename(kBacklightSysfsRoot, name, "brightness", nullptr);
  gchar* text = g_strdup_printf("%ld\n", value);
  const bool written = WriteTextToFile(path, text);
  g_free(text);
  g_free(path);
  return written;
}

bool WriteLogindBrightness(const gchar* name, double maximum, double percentage) {
  if (name == nullptr || !std::isfinite(maximum) ||
      maximum < kMinimumBacklightValue) {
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
      static_cast<guint32>(FlooredBrightnessValue(percentage, maximum));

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
        g_variant_new("(ssu)", "backlight", name, brightness_value),
        nullptr, G_DBUS_CALL_FLAGS_NONE, 2000, nullptr, &error);
    applied = result != nullptr;
    if (error != nullptr) {
      g_error_free(error);
    }
  }

  g_object_unref(connection);
  return applied;
}

// Xlib delivers asynchronous errors through a process wide error handler and
// the default handler prints the error and calls exit(1), which would take the
// whole Flutter application down when the X server rejects a request (for
// example a BadValue for an out of range Backlight property). Capture the error
// for the duration of a call and restore the previous handler afterwards.
//
// Replacing the process wide handler is safe here because every X11 call in this
// backend runs on the GTK main thread and the scopes never nest.
bool g_x11_error_occurred = false;

int HandleX11Error(Display* display, XErrorEvent* event) {
  (void)display;
  (void)event;
  g_x11_error_occurred = true;
  return 0;
}

class ScopedX11ErrorHandler {
 public:
  ScopedX11ErrorHandler() : previous_(XSetErrorHandler(HandleX11Error)) {
    g_x11_error_occurred = false;
  }

  ~ScopedX11ErrorHandler() { XSetErrorHandler(previous_); }

  ScopedX11ErrorHandler(const ScopedX11ErrorHandler&) = delete;
  ScopedX11ErrorHandler& operator=(const ScopedX11ErrorHandler&) = delete;

  bool error_occurred() const { return g_x11_error_occurred; }

 private:
  XErrorHandler previous_;
};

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
    // Only a ranged property describes a min/max pair. For a non-ranged
    // property values[0] and values[1] are just the first two allowed values,
    // so they must not be mistaken for the range.
    if (info->range && info->num_values >= 2 && info->values[1] > info->values[0]) {
      minimum = info->values[0];
      maximum = info->values[1];
      valid = true;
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

  ScopedX11ErrorHandler error_handler;

  const Atom backlight = XInternAtom(display, "Backlight", True);
  if (backlight == None) {
    XCloseDisplay(display);
    return false;
  }

  XRRScreenResources* resources =
      XRRGetScreenResourcesCurrent(display, DefaultRootWindow(display));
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
    const int status = XRRGetOutputProperty(
        display, output, backlight, 0, 4, False, False, AnyPropertyType,
        &actual_type, &actual_format, &items, &bytes_after, &property);
    if (property != nullptr) {
      // Xlib returns 32 bit properties as an array of longs, other formats
      // cannot be interpreted as a brightness value.
      if (status == Success && items > 0 && actual_format == 32) {
        current = static_cast<double>(*reinterpret_cast<long*>(property));
        found = !error_handler.error_occurred();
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

  ScopedX11ErrorHandler error_handler;

  const Atom backlight = XInternAtom(display, "Backlight", True);
  if (backlight == None) {
    XCloseDisplay(display);
    return false;
  }

  XRRScreenResources* resources =
      XRRGetScreenResourcesCurrent(display, DefaultRootWindow(display));
  if (resources == nullptr) {
    XCloseDisplay(display);
    return false;
  }

  bool written = false;
  RROutput output = None;
  double minimum = 0;
  double maximum = 0;
  if (FindX11Backlight(display, resources, backlight, output, minimum, maximum)) {
    long value = BrightnessValue(percentage, minimum, maximum);
    if (minimum == 0 && maximum >= kMinimumBacklightValue &&
        value < kMinimumBacklightValue) {
      value = kMinimumBacklightValue;
    }
    // XRRChangeOutputProperty() returns void, so only an asynchronous error can
    // tell that the X server rejected the value (for example a BadValue for an
    // out of range write). Report the write as failed in that case so the logind
    // fallback still runs instead of reporting a write that never happened.
    XRRChangeOutputProperty(display, output, backlight, XA_INTEGER, 32,
                            PropModeReplace,
                            reinterpret_cast<unsigned char*>(&value), 1);
    XSync(display, False);
    written = !error_handler.error_occurred();
  }

  XRRFreeScreenResources(resources);
  XCloseDisplay(display);
  return written;
}

// canChangeSystemBrightness() can be called from UI code on every frame, and
// answering it may open an X display and query the system bus, so the answer is
// memoized. A brightness write records its outcome here as well, so this value and
// WriteBrightness() tell the same story in both directions.
//
// Like the sysfs device cache, this state is only touched from the GTK main
// thread (method channel handlers), so no synchronization is needed.
//
// The lifetime is long enough to absorb a burst of calls from UI code and short
// enough that a newly granted permission is picked up almost immediately.
constexpr gint64 kCanChangeBrightnessCacheLifetime = 2 * G_USEC_PER_SEC;

bool g_can_change_brightness = false;
gint64 g_can_change_brightness_expires_at = 0;

// Makes the next CanChangeBrightness() call re-run the probe.
void InvalidateCanChangeBrightnessCache() {
  g_can_change_brightness = false;
  g_can_change_brightness_expires_at = 0;
}

// Keeps the memoized answer in sync with what a write just learned: a successful
// write is proof that a backend works, while a failed write only contradicts a
// cached "yes" (a cached "no" should not be re-probed on every failed attempt,
// which would defeat the memoization on machines without a usable backend).
void RecordCanChangeBrightnessOutcome(bool applied) {
  if (applied) {
    g_can_change_brightness = true;
    g_can_change_brightness_expires_at =
        g_get_monotonic_time() + kCanChangeBrightnessCacheLifetime;
    return;
  }

  if (g_can_change_brightness) {
    InvalidateCanChangeBrightnessCache();
  }
}

bool ProbeCanChangeBrightness() {
  gchar* name = nullptr;
  double maximum = 0;
  const bool has_sysfs = ResolveSysfsBacklight(&name, &maximum);

  bool sysfs_writable = false;
  if (has_sysfs) {
    gchar* path = g_build_filename(kBacklightSysfsRoot, name, "brightness", nullptr);
    sysfs_writable = g_access(path, W_OK) == 0;
    g_free(path);
  }
  g_free(name);

  if (sysfs_writable) {
    return true;
  }

  double minimum = 0;
  double x11_maximum = 0;
  double current = 0;
  if (ReadX11Brightness(minimum, x11_maximum, current)) {
    return true;
  }

  // logind can change the brightness even when sysfs is not writable directly,
  // but it needs a backlight class device to hand to SetBrightness. A reachable
  // system bus alone is not enough: a desktop machine with an external monitor
  // has no backlight device at all and every write would fail.
  if (!has_sysfs) {
    return false;
  }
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

}  // namespace

bool ReadBrightness(double& minimum, double& maximum, double& current,
                    gchar** device_name) {
  if (device_name != nullptr) {
    *device_name = nullptr;
  }

  gchar* name = nullptr;
  double device_maximum = 0;
  if (ResolveSysfsBacklight(&name, &device_maximum)) {
    double device_current = 0;
    if (ReadSysfsCurrent(name, device_current)) {
      minimum = 0;
      maximum = device_maximum;
      current = device_current;
      if (device_name != nullptr) {
        *device_name = name;
      } else {
        g_free(name);
      }
      return true;
    }

    // The device disappeared or stopped being readable, rediscover it next time
    // instead of polling a stale device forever.
    InvalidateSysfsBacklightCache();
  }
  g_free(name);

  return ReadX11Brightness(minimum, maximum, current);
}

bool WriteBrightness(double percentage) {
  // NaN cannot be ordered against the supported range, so it is rejected instead
  // of being mapped to 0 by BrightnessValue() (which would turn the screen down).
  if (std::isnan(percentage)) {
    return false;
  }

  // The 0.0 - 1.0 clamp lives in BrightnessValue() so the conversion has a single
  // source of truth.
  gchar* name = nullptr;
  double maximum = 0;
  const bool has_sysfs = ResolveSysfsBacklight(&name, &maximum);

  bool applied = false;
  if (has_sysfs && WriteSysfsBrightness(name, maximum, percentage)) {
    applied = true;
  } else if (WriteX11Brightness(percentage)) {
    applied = true;
  } else if (has_sysfs && WriteLogindBrightness(name, maximum, percentage)) {
    applied = true;
  }

  // Keep canChangeSystemBrightness() in sync with what the write just learned.
  RecordCanChangeBrightnessOutcome(applied);

  g_free(name);
  return applied;
}

bool CanChangeBrightness() {
  const gint64 now = g_get_monotonic_time();
  if (now < g_can_change_brightness_expires_at) {
    return g_can_change_brightness;
  }

  g_can_change_brightness = ProbeCanChangeBrightness();
  g_can_change_brightness_expires_at = now + kCanChangeBrightnessCacheLifetime;
  return g_can_change_brightness;
}

}  // namespace screen_brightness_linux
