#include "settings.h"

Overview overview_controls;

static GtkWidget *tile(GtkWidget *parent) {
    GtkWidget *box = settings_column(parent, 16);
    settings_style(box, "tile");
    return box;
}

static GtkWidget *radio_tile(GtkWidget *parent, SettingsPage page, GtkWidget **description) {
    GtkWidget *box = tile(parent), *line = row(box);
    gtk_widget_set_hexpand(settings_link_to(line, page, NULL), TRUE);
    GtkWidget *toggle = gtk_switch_new();
    gtk_widget_set_sensitive(toggle, FALSE);
    gtk_widget_set_tooltip_text(toggle, page == NETWORK_PAGE ? "Toggle Wi-Fi" : "Toggle Bluetooth");
    gtk_container_add(GTK_CONTAINER(line), toggle);
    *description = caption(box, "Unavailable");
    settings_style(*description, "muted");
    return toggle;
}

static void mode(GtkWidget *parent, const char *title, const char *service, const char *action) {
    GtkWidget *line = row(tile(parent));
    caption(line, title);
    GtkWidget *toggle = gtk_switch_new();
    gtk_container_add(GTK_CONTAINER(line), toggle);
    atk_object_set_name(gtk_widget_get_accessible(toggle), title);
    GDBusConnection *bus = g_application_get_dbus_connection(g_application_get_default());
    g_autofree char *name = g_strconcat("local.fuji.", service, NULL);
    g_autofree char *path = g_strconcat("/local/fuji/", service, NULL);
    g_autoptr(GDBusActionGroup) group = g_dbus_action_group_get(bus, name, path);
    gtk_widget_insert_action_group(line, "service", G_ACTION_GROUP(group));
    gtk_actionable_set_action_name(GTK_ACTIONABLE(toggle), action);
}

void overview_page(GtkWidget *panel) {
    Overview *o = &overview_controls;
    GtkWidget *heading = panel_header(panel, "overview", 0);
    o->theme_title = fuji_label(heading, "", "highlight");
    gtk_label_set_xalign(GTK_LABEL(o->theme_title), 1);
    GtkWidget *pair = row(panel);
    gtk_box_set_spacing(GTK_BOX(pair), SECTION_GAP);
    gtk_box_set_homogeneous(GTK_BOX(pair), TRUE);
    o->wifi = radio_tile(pair, NETWORK_PAGE, &o->network);
    o->radio = radio_tile(pair, BLUETOOTH_PAGE, &o->devices);
    GtkWidget *audio = tile(panel);
    for (int i = 0; i < 2; i++) {
        GtkWidget *line = row(audio);
        GtkWidget *link = settings_link_to(line, AUDIO_PAGE, i ? "󰍬   Microphone  󰅂" : "󰕾   Output      󰅂");
        gtk_widget_set_size_request(link, 156, -1);
        o->slider[i] = gtk_scale_new(GTK_ORIENTATION_HORIZONTAL, NULL);
        gtk_scale_add_mark(GTK_SCALE(o->slider[i]), 100, GTK_POS_BOTTOM, NULL);
        gtk_scale_set_draw_value(GTK_SCALE(o->slider[i]), FALSE);
        gtk_box_pack_start(GTK_BOX(line), o->slider[i], TRUE, TRUE, 0);
        o->level[i] = fuji_label(line, "—", "highlight");
        gtk_widget_set_size_request(o->level[i], 52, -1);
        o->mute[i] = gtk_button_new_with_label("Mute");
        gtk_widget_set_size_request(o->mute[i], 80, -1);
        gtk_container_add(GTK_CONTAINER(line), o->mute[i]);
    }
    GtkWidget *battery = tile(panel), *line = row(battery);
    settings_link_to(line, POWER_PAGE, "󰁹   Battery & power    󰅂");
    o->battery = fuji_label(line, "—", "highlight");
    o->estimate = fuji_label(line, "", "muted");
    o->profiles = row(battery);
    gtk_box_set_homogeneous(GTK_BOX(o->profiles), TRUE);
    fuji_label(panel, "Modes", "highlight");
    pair = row(panel);
    gtk_box_set_spacing(GTK_BOX(pair), SECTION_GAP);
    gtk_box_set_homogeneous(GTK_BOX(pair), TRUE);
    mode(pair, "󰅶   Stay awake", "Bar", "service.awake");
    mode(pair, "󰂚   Do not disturb", "Notifications", "service.dnd");
}
