#include "control.h"
#include <upower.h>

#define PROFILES "org.freedesktop.UPower.PowerProfiles"
static GDBusProxy *profiles;
static GtkWidget *charge, *bar, *detail, *choices;

static void battery(UpDevice *device, GParamSpec *property G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    if (!window) return;
    gboolean present;
    UpDeviceState state;
    double percent, rate, energy, full;
    gint64 empty, charged;
    g_object_get(device, "is-present", &present, "state", &state, "percentage", &percent,
        "energy-rate", &rate, "energy", &energy, "energy-full", &full,
        "time-to-empty", &empty, "time-to-full", &charged, NULL);
    gtk_widget_set_visible(bar, present);
    gtk_widget_set_visible(detail, present);
    if (!present) {
        gtk_label_set_text(GTK_LABEL(charge), "No battery");
        return;
    }
    g_autofree char *title = g_strdup_printf("%.0f%%  ·  %s", percent, up_device_state_to_string(state));
    gtk_label_set_text(GTK_LABEL(charge), title);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), CLAMP(percent / 100., 0, 1));
    gint64 minutes = (state == UP_DEVICE_STATE_CHARGING ? charged : empty) / 60;
    g_autofree char *time = minutes > 0 ? g_strdup_printf("  ·  %ldh %02ldm %s",
        (long)(minutes/60), (long)(minutes%60), state == UP_DEVICE_STATE_CHARGING ? "to full" : "left") : NULL;
    g_autofree char *text = g_strdup_printf("%.1f / %.1f Wh  ·  %.1f W%s", energy, full, rate, time ? time : "");
    gtk_label_set_text(GTK_LABEL(detail), text);
}

static void select_profile(GtkButton *b G_GNUC_UNUSED, gpointer name) {
    status("");
    g_dbus_proxy_call(profiles, "org.freedesktop.DBus.Properties.Set",
        g_variant_new("(ssv)", PROFILES, "ActiveProfile", g_variant_new_string(name)),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, completed, NULL);
}

static void highlight(void) {
    if (!window) return;
    g_autoptr(GVariant) active = g_dbus_proxy_get_cached_property(profiles, "ActiveProfile");
    g_autoptr(GList) buttons = gtk_container_get_children(GTK_CONTAINER(choices));
    for (GList *it = buttons; it; it = it->next) {
        GtkStyleContext *style = gtk_widget_get_style_context(it->data);
        if (active && g_str_equal(g_object_get_data(it->data, "name"), g_variant_get_string(active, NULL)))
            gtk_style_context_add_class(style, "active");
        else gtk_style_context_remove_class(style, "active");
    }
}

static void build(GtkWidget *panel) {
    UpClient *client = up_client_new();
    UpDevice *device = client ? up_client_get_display_device(client) : NULL;
    if (device) {
        charge = fuji_label(panel, "", "value");
        bar = gtk_progress_bar_new();
        gtk_container_add(GTK_CONTAINER(panel), bar);
        detail = fuji_label(panel, "", NULL);
        gtk_widget_set_no_show_all(bar, TRUE);
        gtk_widget_set_no_show_all(detail, TRUE);
        g_signal_connect(device, "notify", G_CALLBACK(battery), NULL);
        battery(device, NULL, NULL);
        g_autoptr(GPtrArray) devices = up_client_get_devices2(client);
        for (guint i = 0; devices && i < devices->len; i++) {
            double health;
            int cycles;
            UpDeviceKind kind;
            gboolean system;
            g_object_get(devices->pdata[i], "kind", &kind, "power-supply", &system, "capacity", &health,
                         "charge-cycles", &cycles, NULL);
            if (kind != UP_DEVICE_KIND_BATTERY || !system || health <= 0) continue;
            g_autofree char *count = cycles >= 0 ? g_strdup_printf("  ·  %d cycles", cycles) : NULL;
            g_autofree char *text = g_strdup_printf("Battery health   %.1f%%%s", health, count ? count : "");
            fuji_label(panel, text, "muted");
        }
    } else fuji_label(panel, "UPower unavailable", "muted");
    profiles = g_dbus_proxy_new_for_bus_sync(G_BUS_TYPE_SYSTEM, 0, NULL, PROFILES,
        "/org/freedesktop/UPower/PowerProfiles", PROFILES, NULL, NULL);
    g_autoptr(GVariant) options = profiles ? g_dbus_proxy_get_cached_property(profiles, "Profiles") : NULL;
    if (!options) { status("Power profiles unavailable"); return; }
    fuji_label(panel, "Power profile", "muted");
    choices = row(panel);
    gtk_box_set_homogeneous(GTK_BOX(choices), TRUE);
    for (gsize i = 0; i < g_variant_n_children(options); i++) {
        g_autoptr(GVariant) option = g_variant_get_child_value(options, i);
        char *name;
        if (!g_variant_lookup(option, "Profile", "s", &name)) continue;
        GtkWidget *b = button(choices, name, G_CALLBACK(select_profile), name);
        g_object_set_data_full(G_OBJECT(b), "name", name, g_free);
        gtk_widget_set_hexpand(b, TRUE);
    }
    g_signal_connect(profiles, "g-properties-changed", G_CALLBACK(highlight), NULL);
    highlight();
}

int main(void) {
    return control("Power", "Battery & power", build);
}
