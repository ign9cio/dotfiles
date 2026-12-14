#include "events.h"
#include <gio/gio.h>

static const struct {
    const char *source, *tag, *title, *body;
    guint8 urgency;
} events[] = {
    [BATTERY_LOW] = {"Power", "battery", "Battery low", "Connect your charger", 2},
    [BATTERY_CRITICAL] = {"Power", "battery", "Battery critical", "Plug in now to keep working", 2},
    [BATTERY_FULL] = {"Power", "battery", "Battery full", "Charging complete", 1},
    [WIFI_ON] = {"System", "wifi", "Wi-Fi on", "", 0},
    [WIFI_OFF] = {"System", "wifi", "Wi-Fi off", "", 0},
    [BLUETOOTH_ON] = {"System", "bluetooth", "Bluetooth on", "", 0},
    [BLUETOOTH_OFF] = {"System", "bluetooth", "Bluetooth off", "", 0},
};

void fuji_notify(FujiEvent event) {
    static GDBusConnection *bus;
    if (!bus) bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (!bus) return;
    GVariantBuilder hints;
    g_variant_builder_init(&hints, G_VARIANT_TYPE_VARDICT);
    g_variant_builder_add(&hints, "{sv}", "urgency", g_variant_new_byte(events[event].urgency));
    g_variant_builder_add(&hints, "{sv}", "x-canonical-private-synchronous",
                          g_variant_new_string(events[event].tag));
    g_dbus_connection_call(bus, "org.freedesktop.Notifications", "/org/freedesktop/Notifications",
        "org.freedesktop.Notifications", "Notify", g_variant_new("(susssasa{sv}i)",
        events[event].source, 0u, "", events[event].title, events[event].body, NULL, &hints, -1),
        NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
}
