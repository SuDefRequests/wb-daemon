// wb-daemon: background service that publishes wireless device batteries on
// the session bus, so every consumer (CLI, tray, widgets, scripts) shares one
// HID poller instead of each opening the devices itself.
#include <gio/gio.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "core.h"
#include "platform_compat.h"

namespace {

constexpr const char *kName = "org.wb.Daemon";
constexpr const char *kPath = "/org/wb/Daemon";
constexpr const char *kVersion = "0.1.0";

// HID polls can take a second or two; cache the result so a burst of CLI or
// widget calls does not reopen every device.
constexpr gint64 kCacheTtlUs = 5 * G_TIME_SPAN_SECOND;

std::vector<DeviceStatus> g_cached;
gint64 g_cachedAt = 0;
GDBusConnection *g_conn = nullptr;
std::vector<DeviceStatus> g_last;  // for change signals

const std::vector<DeviceStatus> &CachedDevices() {
    gint64 now = g_get_monotonic_time();
    if (g_cachedAt == 0 || now - g_cachedAt > kCacheTtlUs) {
        g_cached = PollDevices();
        g_cachedAt = now;
    }
    return g_cached;
}

const char kIntrospection[] =
    "<node>"
    "  <interface name='org.wb.Daemon'>"
    "    <method name='ListDevices'>"
    "      <arg type='a(ssib)' direction='out'/>"
    "    </method>"
    "    <signal name='DeviceAdded'>"
    "      <arg type='s' name='key'/>"
    "      <arg type='s' name='name'/>"
    "      <arg type='s' name='via'/>"
    "      <arg type='i' name='percent'/>"
    "      <arg type='b' name='charging'/>"
    "    </signal>"
    "    <signal name='DeviceRemoved'>"
    "      <arg type='s' name='key'/>"
    "    </signal>"
    "    <property name='Version' type='s' access='read'/>"
    "  </interface>"
    "</node>";

void MethodCall(GDBusConnection *, const gchar *, const gchar *, const gchar *,
                const gchar *method, GVariant *, GDBusMethodInvocation *inv, gpointer) {
    if (g_strcmp0(method, "ListDevices") != 0) {
        g_dbus_method_invocation_return_error(inv, G_DBUS_ERROR,
                                             G_DBUS_ERROR_UNKNOWN_METHOD,
                                             "Unknown method %s", method);
        return;
    }

    GVariantBuilder b;
    g_variant_builder_init(&b, G_VARIANT_TYPE("a(ssib)"));
    for (const auto &d : CachedDevices()) {
        std::string name = WideToUtf8(d.name), via = WideToUtf8(d.via);
        g_variant_builder_add(&b, "(ssib)", name.c_str(), via.c_str(), d.percent,
                             d.charging ? TRUE : FALSE);
    }
    g_dbus_method_invocation_return_value(inv, g_variant_new("(a(ssib))", &b));
}

GVariant *GetProperty(GDBusConnection *, const gchar *, const gchar *, const gchar *,
                      const gchar *name, GError **, gpointer) {
    if (g_strcmp0(name, "Version") == 0) return g_variant_new_string(kVersion);
    return nullptr;
}

const GDBusInterfaceVTable kVtable = { MethodCall, GetProperty, nullptr };

bool Contains(const std::vector<DeviceStatus> &list, const std::wstring &key) {
    for (const auto &d : list) {
        if (d.key == key) return true;
    }
    return false;
}

// Re-polls and emits DeviceAdded / DeviceRemoved so consumers (tray,
// notifications, widgets) can react without polling themselves.
gboolean Rescan(gpointer) {
    g_cachedAt = 0;  // bypass the cache
    const std::vector<DeviceStatus> &now = CachedDevices();

    for (const auto &d : now) {
        if (Contains(g_last, d.key)) continue;
        std::string key = WideToUtf8(d.key), name = WideToUtf8(d.name), via = WideToUtf8(d.via);
        g_dbus_connection_emit_signal(g_conn, nullptr, kPath, "org.wb.Daemon", "DeviceAdded",
                                      g_variant_new("(sssib)", key.c_str(), name.c_str(),
                                                    via.c_str(), d.percent,
                                                    d.charging ? TRUE : FALSE),
                                      nullptr);
    }
    for (const auto &o : g_last) {
        if (Contains(now, o.key)) continue;
        std::string key = WideToUtf8(o.key);
        g_dbus_connection_emit_signal(g_conn, nullptr, kPath, "org.wb.Daemon", "DeviceRemoved",
                                      g_variant_new("(s)", key.c_str()), nullptr);
    }

    g_last = now;
    return G_SOURCE_CONTINUE;
}

void OnNameAcquired(GDBusConnection *, const gchar *, gpointer) {
    g_print("wb-daemon %s on %s\n", kVersion, kName);
}

// Another instance already owns the bus name: leave instead of running
// invisibly behind it.
void OnNameLost(GDBusConnection *, const gchar *, gpointer data) {
    g_printerr("wb-daemon: another instance is already running\n");
    g_main_loop_quit(static_cast<GMainLoop *>(data));
}

}  // namespace

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--dump") == 0) {  // one-shot JSON, for debugging
            std::printf("%s\n", DevicesToJson(PollDevices()).c_str());
            return 0;
        }
    }

    GError *error = nullptr;

    GDBusConnection *conn = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, &error);
    g_conn = conn;
    if (conn == nullptr) {
        std::fprintf(stderr, "wb-daemon: cannot connect to the session bus: %s\n", error->message);
        g_error_free(error);
        return 1;
    }

    GDBusNodeInfo *node = g_dbus_node_info_new_for_xml(kIntrospection, &error);
    if (node == nullptr) {
        std::fprintf(stderr, "wb-daemon: bad introspection XML: %s\n", error->message);
        return 1;
    }

    guint id = g_dbus_connection_register_object(conn, kPath, node->interfaces[0],
                                                &kVtable, nullptr, nullptr, &error);
    if (id == 0) {
        std::fprintf(stderr, "wb-daemon: cannot register object: %s\n", error->message);
        return 1;
    }

    GMainLoop *loop = g_main_loop_new(nullptr, FALSE);

    g_bus_own_name_on_connection(conn, kName, G_BUS_NAME_OWNER_FLAGS_NONE,
                                OnNameAcquired, OnNameLost, loop, nullptr);

    // Seed the baseline so the first rescan does not report every device as new.
    g_last = CachedDevices();
    g_timeout_add_seconds(30, Rescan, nullptr);

    g_main_loop_run(loop);
    return 0;
}
