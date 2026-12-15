/* UPower's display device aggregates multiple batteries. No GTK or polling. */
#include <upower.h>
#include "events.h"

static int band(UpDeviceState state, double percent) {
    if (state == UP_DEVICE_STATE_DISCHARGING) {
        if (percent <= 10) return BATTERY_CRITICAL;
        if (percent <= 25) return BATTERY_LOW;
    }
    if (percent >= 100 && (state == UP_DEVICE_STATE_FULLY_CHARGED ||
                           state == UP_DEVICE_STATE_CHARGING)) return BATTERY_FULL;
    return -1;
}

static void update(GDBusProxy *device, GVariant *changed G_GNUC_UNUSED,
                   char **invalidated G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    static int previous = -1;
    g_autoptr(GVariant) present = g_dbus_proxy_get_cached_property(device, "IsPresent");
    g_autoptr(GVariant) state = g_dbus_proxy_get_cached_property(device, "State");
    g_autoptr(GVariant) percent = g_dbus_proxy_get_cached_property(device, "Percentage");
    int current = present && g_variant_get_boolean(present) && state && percent ?
        band(g_variant_get_uint32(state), g_variant_get_double(percent)) : -1;
    if (current != -1 && current != previous) fuji_notify(current);
    previous = current;
}

int main(void) {
    GDBusProxy *device = g_dbus_proxy_new_for_bus_sync(G_BUS_TYPE_SYSTEM, 0, NULL,
        "org.freedesktop.UPower", "/org/freedesktop/UPower/devices/DisplayDevice",
        "org.freedesktop.UPower.Device", NULL, NULL);
    if (!device) return 1;
    g_signal_connect(device, "g-properties-changed", G_CALLBACK(update), NULL);
    update(device, NULL, NULL, NULL);
    g_main_loop_run(g_main_loop_new(NULL, FALSE));
    return 0;
}
