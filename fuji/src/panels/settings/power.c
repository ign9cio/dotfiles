#include "settings.h"
#include <upower.h>

#define PROFILES "org.freedesktop.UPower.PowerProfiles"
static GDBusProxy *profiles;
static GtkWidget *charge, *bar, *detail, *choices, *estimate, *source, *draw;

static void battery(UpDevice *device) {
    if (!window || !gtk_widget_get_visible(window)) return;
    gboolean present;
    UpDeviceState state;
    double percent, rate, energy, full;
    gint64 empty, charged;
    g_object_get(device, "is-present", &present, "state", &state, "percentage", &percent,
        "energy-rate", &rate, "energy", &energy, "energy-full", &full,
        "time-to-empty", &empty, "time-to-full", &charged, NULL);
    gtk_widget_set_visible(bar, present);
    gtk_widget_set_visible(detail, present && full > 0);
    gtk_widget_set_visible(draw, present && rate > 0);
    if (!present) {
        gtk_label_set_text(GTK_LABEL(charge), "No battery");
        gtk_label_set_text(GTK_LABEL(source), "");
        gtk_label_set_text(GTK_LABEL(estimate), "");
        return;
    }
    const char *mode = state == UP_DEVICE_STATE_CHARGING ? "󰂄  Charging" :
                       state == UP_DEVICE_STATE_DISCHARGING ? "󰁹  On battery" :
                       state == UP_DEVICE_STATE_FULLY_CHARGED ? "󰁹  Fully charged" : up_device_state_to_string(state);
    gtk_label_set_text(GTK_LABEL(source), mode);
    g_autofree char *title = g_strdup_printf("%.0f%%", percent);
    gtk_label_set_text(GTK_LABEL(charge), title);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), CLAMP(percent / 100., 0, 1));
    gint64 minutes = (state == UP_DEVICE_STATE_CHARGING ? charged :
                      state == UP_DEVICE_STATE_DISCHARGING ? empty : 0) / 60;
    g_autofree char *time = minutes > 0 ? g_strdup_printf("%ld h %02ld min %s",
        (long)(minutes/60), (long)(minutes%60), state == UP_DEVICE_STATE_CHARGING ? "to full" : "left") : NULL;
    gtk_label_set_text(GTK_LABEL(estimate), time ? time : "");
    g_autofree char *text = g_strdup_printf("%.1f / %.1f Wh", energy, full);
    gtk_label_set_text(GTK_LABEL(detail), text);
    g_autofree char *watts = g_strdup_printf("%.1f W%s", rate, state == UP_DEVICE_STATE_DISCHARGING ? " draw" : "");
    gtk_label_set_text(GTK_LABEL(draw), watts);
}

static void completed(GObject *object, GAsyncResult *result, gpointer data G_GNUC_UNUSED) {
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_proxy_call_finish(G_DBUS_PROXY(object), result, &error);
    if (error) page_status(POWER_PAGE, error->message);
}

static void select_profile(GtkButton *b G_GNUC_UNUSED, gpointer name) {
    page_status(POWER_PAGE, "");
    g_dbus_proxy_call(profiles, "org.freedesktop.DBus.Properties.Set",
        g_variant_new("(ssv)", PROFILES, "ActiveProfile", g_variant_new_string(name)),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, completed, NULL);
}

static void highlight(void) {
    if (!window || !gtk_widget_get_visible(window)) return;
    g_autoptr(GVariant) active = g_dbus_proxy_get_cached_property(profiles, "ActiveProfile");
    g_autoptr(GList) buttons = gtk_container_get_children(GTK_CONTAINER(choices));
    for (GList *it = buttons; it; it = it->next) {
        GtkStyleContext *style = gtk_widget_get_style_context(it->data);
        if (active && g_str_equal(g_object_get_data(it->data, "name"), g_variant_get_string(active, NULL)))
            gtk_style_context_add_class(style, "active");
        else gtk_style_context_remove_class(style, "active");
        GtkStyleContext *quick = gtk_widget_get_style_context(g_object_get_data(it->data, "quick"));
        if (gtk_style_context_has_class(style, "active")) gtk_style_context_add_class(quick, "active");
        else gtk_style_context_remove_class(quick, "active");
    }
}

static void metric(GtkWidget *line, const char *name, const char *value) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 7);
    gtk_container_add(GTK_CONTAINER(line), box);
    fuji_label(box, name, "muted");
    fuji_label(box, value, "metric");
}

void power_page(GtkWidget *panel) {
    source = fuji_label(panel_header(panel, "power", 0), "", "highlight");
    UpClient *client = up_client_new();
    UpDevice *device = client ? up_client_get_display_device(client) : NULL;
    if (device) {
        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
        gtk_widget_set_name(card, "charge");
        gtk_container_add(GTK_CONTAINER(panel), card);
        GtkWidget *top = row(card);
        charge = fuji_label(top, "", "percentage");
        gtk_widget_set_hexpand(charge, TRUE);
        estimate = fuji_label(top, "", "highlight");
        g_object_bind_property(charge, "label", overview_controls.battery, "label", G_BINDING_SYNC_CREATE);
        g_object_bind_property(estimate, "label", overview_controls.estimate, "label", G_BINDING_SYNC_CREATE);
        bar = gtk_progress_bar_new();
        gtk_container_add(GTK_CONTAINER(card), bar);
        GtkWidget *bottom = row(card);
        detail = fuji_label(bottom, "", "muted");
        gtk_widget_set_hexpand(detail, TRUE);
        draw = fuji_label(bottom, "", "muted");
        gtk_widget_set_no_show_all(draw, TRUE);
        gtk_widget_set_no_show_all(bar, TRUE);
        gtk_widget_set_no_show_all(detail, TRUE);
        g_signal_connect(device, "notify", G_CALLBACK(battery), NULL);
        g_signal_connect_swapped(window, "show", G_CALLBACK(battery), device);
        g_autoptr(GPtrArray) devices = up_client_get_devices2(client);
        for (guint i = 0; devices && i < devices->len; i++) {
            double health;
            int cycles;
            UpDeviceKind kind;
            gboolean system;
            g_object_get(devices->pdata[i], "kind", &kind, "power-supply", &system, "capacity", &health,
                         "charge-cycles", &cycles, NULL);
            if (kind != UP_DEVICE_KIND_BATTERY || !system || (health <= 0 && cycles < 0)) continue;
            GtkWidget *stats = row(panel);
            settings_style(stats, "settings-group");
            gtk_box_set_homogeneous(GTK_BOX(stats), TRUE);
            g_autofree char *count = g_strdup_printf("%d", cycles);
            g_autofree char *capacity = g_strdup_printf("%.1f%%", health);
            if (health > 0) metric(stats, "Battery health", capacity);
            if (cycles >= 0) metric(stats, "Charge cycles", count);
        }
    } else fuji_label(panel, "UPower unavailable", "muted");
    profiles = g_dbus_proxy_new_for_bus_sync(G_BUS_TYPE_SYSTEM, 0, NULL, PROFILES,
        "/org/freedesktop/UPower/PowerProfiles", PROFILES, NULL, NULL);
    g_autoptr(GVariant) options = profiles ? g_dbus_proxy_get_cached_property(profiles, "Profiles") : NULL;
    if (!options) { page_status(POWER_PAGE, "Power profiles unavailable"); return; }
    choices = row(settings_group(panel, "Power profile"));
    gtk_box_set_homogeneous(GTK_BOX(choices), TRUE);
    for (gsize i = 0; i < g_variant_n_children(options); i++) {
        g_autoptr(GVariant) option = g_variant_get_child_value(options, i);
        char *name;
        if (!g_variant_lookup(option, "Profile", "s", &name)) continue;
        const char *title = g_str_equal(name, "power-saver") ? "󰌪  Power saver" :
                            g_str_equal(name, "balanced") ? "󰓅  Balanced" :
                            g_str_equal(name, "performance") ? "󱐋  Performance" : name;
        GtkWidget *b = button(choices, title, G_CALLBACK(select_profile), name);
        GtkWidget *quick = button(overview_controls.profiles, title, G_CALLBACK(select_profile), name);
        g_object_set_data(G_OBJECT(b), "quick", quick);
        g_object_set_data_full(G_OBJECT(b), "name", name, g_free);
        gtk_widget_set_hexpand(b, TRUE);
    }
    g_signal_connect(profiles, "g-properties-changed", G_CALLBACK(highlight), NULL);
    g_signal_connect_after(window, "show", G_CALLBACK(highlight), NULL);
}
