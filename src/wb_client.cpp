// SDK implementation: thin D-Bus client for org.wb.Daemon.
#include <gio/gio.h>

#include <cstdlib>
#include <cstring>

#include "wb.h"

wb_device_t *wb_list(int *count) {
    if (count) *count = 0;

    GError *error = nullptr;
    GDBusConnection *conn = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, &error);
    if (conn == nullptr) {
        g_error_free(error);
        return nullptr;
    }

    GVariant *reply = g_dbus_connection_call_sync(
        conn, "org.wb.Daemon", "/org/wb/Daemon", "org.wb.Daemon", "ListDevices",
        nullptr, G_VARIANT_TYPE("(a(ssib))"), G_DBUS_CALL_FLAGS_NONE, -1, nullptr, &error);
    g_object_unref(conn);

    if (reply == nullptr) {
        g_error_free(error);
        return nullptr;
    }

    GVariantIter *it = nullptr;
    g_variant_get(reply, "(a(ssib))", &it);
    g_variant_unref(reply);

    int n = 0;
    wb_device_t *out = static_cast<wb_device_t *>(std::calloc(
        static_cast<gsize>(g_variant_iter_n_children(it)) ? g_variant_iter_n_children(it) : 1,
        sizeof(wb_device_t)));
    if (out == nullptr) {
        g_variant_iter_free(it);
        return nullptr;
    }

    const char *name = nullptr, *via = nullptr;
    int percent = 0;
    gboolean charging = FALSE;
    while (g_variant_iter_loop(it, "(&s&sib)", &name, &via, &percent, &charging)) {
        out[n].name = g_strdup(name);
        out[n].via = g_strdup(via);
        out[n].percent = percent;
        out[n].charging = charging ? 1 : 0;
        n++;
    }
    g_variant_iter_free(it);

    if (count) *count = n;
    return out;
}

void wb_free(wb_device_t *devices, int count) {
    if (devices == nullptr) return;
    for (int i = 0; i < count; i++) {
        g_free(devices[i].name);
        g_free(devices[i].via);
    }
    std::free(devices);
}
