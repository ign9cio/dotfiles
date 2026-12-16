#include "settings.h"
#include "preferences.h"

GtkWidget *shell_preview;
static GtkWidget *clock_preview;

enum { CHOICE_WIDTH = 210 };

static GtkWidget *choice_row(GtkWidget *box, const char *name) {
    GtkWidget *line = row(box);
    caption(line, name);
    GtkWidget *combo = gtk_combo_box_text_new();
    gtk_widget_set_size_request(combo, CHOICE_WIDTH, -1);
    gtk_container_add(GTK_CONTAINER(line), combo);
    return combo;
}

static void save(const char *key, int value) {
    g_autoptr(GError) error = NULL;
    if (save_preference(key, value, &error) && g_str_equal(key, "idle")) {
        g_autoptr(GSubprocess) proc = g_subprocess_new(0, &error, "systemctl", "--user",
                                                       "restart", "fuji-idle.service", NULL);
        if (proc) g_subprocess_wait_check(proc, NULL, &error);
    }
    page_status(SHELL, error ? error->message : "");
}

static void selected(GtkComboBox *combo, gpointer data) {
    const char *id = gtk_combo_box_get_active_id(combo);
    if (!id) return;
    save(data, atoi(id));
    if (g_str_equal((char *)data, "clock-format"))
        gtk_label_set_text(GTK_LABEL(clock_preview), atoi(id) == 12 ? "  9:35 PM  " : "  21:35  ");
}

static void option(GtkWidget *panel, const char *name, const char *key, int fallback,
                   const char *choices) {
    GtkWidget *combo = choice_row(panel, name);
    g_auto(GStrv) values = g_strsplit(choices, "|", -1);
    for (int i = 0; values[i]; i++) {
        g_auto(GStrv) pair = g_strsplit(values[i], ":", 2);
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), pair[0], pair[1]);
    }
    g_autofree char *value = g_strdup_printf("%d", preference(key, fallback));
    gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), value);
    g_signal_connect(combo, "changed", G_CALLBACK(selected), (gpointer)key);
}

static void visible_control(GtkToggleButton *toggle, gpointer key) {
    save(key, gtk_toggle_button_get_active(toggle));
}

#define PORTAL "org.freedesktop.portal.Desktop"
#define DESKTOP "/org/freedesktop/portal/desktop"

static guint folder_subscription;

static void show_folder(GtkButton *button, const char *path) {
    g_object_set_data_full(G_OBJECT(button), "directory", g_strdup(path), g_free);
    g_autofree char *full = g_filename_display_name(path);
    g_autofree char *home = g_filename_display_name(g_get_home_dir());
    const char *suffix = g_str_has_prefix(full, home) ? full + strlen(home) : NULL;
    g_autofree char *short_name = suffix && (!*suffix || *suffix == '/') ? g_strconcat("~", suffix, NULL) : NULL;
    gtk_label_set_text(g_object_get_data(G_OBJECT(button), "directory-label"), short_name ? short_name : full);
    gtk_widget_set_tooltip_text(GTK_WIDGET(button), full);
}

static void finish_folder(GDBusConnection *bus, GtkButton *button, const char *error) {
    g_dbus_connection_signal_unsubscribe(bus, folder_subscription);
    folder_subscription = 0;
    if (!window) return;
    gtk_widget_set_sensitive(GTK_WIDGET(button), TRUE);
    page_status(SHELL, error ? error : "");
}

static void folder_response(GDBusConnection *bus, const char *sender G_GNUC_UNUSED,
                            const char *object G_GNUC_UNUSED, const char *iface G_GNUC_UNUSED,
                            const char *signal G_GNUC_UNUSED, GVariant *reply, gpointer data) {
    GtkButton *button = data;
    guint code;
    g_autoptr(GVariant) results = NULL;
    g_variant_get(reply, "(u@a{sv})", &code, &results);
    if (code || !window) {
        finish_folder(bus, button, code == 1 ? NULL : "Could not open the folder picker");
        return;
    }
    g_auto(GStrv) uris = NULL;
    if (!g_variant_lookup(results, "uris", "^as", &uris) || !uris[0]) {
        finish_folder(bus, button, "No folder returned");
        return;
    }
    g_autoptr(GFile) folder = g_file_new_for_uri(uris[0]);
    g_autofree char *path = g_file_get_path(folder);
    if (!path || !g_file_test(path, G_FILE_TEST_IS_DIR)) {
        finish_folder(bus, button, "Choose a local folder");
        return;
    }
    g_autoptr(GError) error = NULL;
    const char *file = g_object_get_data(G_OBJECT(button), "path");
    if (g_file_set_contents(file, path, -1, &error)) show_folder(button, path);
    finish_folder(bus, button, error ? error->message : NULL);
}

static void folder_started(GObject *object, GAsyncResult *result, gpointer data) {
    g_autoptr(GtkButton) button = data;
    g_autoptr(GError) error = NULL;
    GDBusConnection *bus = G_DBUS_CONNECTION(object);
    g_autoptr(GVariant) reply = g_dbus_connection_call_finish(bus, result, &error);
    if (error && folder_subscription) finish_folder(bus, button, error->message);
}

static void choose_folder(GtkButton *button, gpointer unused G_GNUC_UNUSED) {
    if (folder_subscription) return;
    GDBusConnection *bus = g_application_get_dbus_connection(g_application_get_default());
    g_autofree char *sender = g_strdup(g_dbus_connection_get_unique_name(bus) + 1);
    g_strdelimit(sender, ".", '_');
    g_autofree char *token = g_strdup_printf("fuji_%u", g_random_int());
    g_autofree char *path = g_strdup_printf(DESKTOP "/request/%s/%s", sender, token);
    /* Subscribe before OpenFile: the response can arrive before its method reply. */
    folder_subscription = g_dbus_connection_signal_subscribe(bus, PORTAL, "org.freedesktop.portal.Request",
        "Response", path, NULL, 0, folder_response, g_object_ref(button), g_object_unref);
    gtk_widget_set_sensitive(GTK_WIDGET(button), FALSE);
    GVariantBuilder opts = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE_VARDICT);
    g_variant_builder_add(&opts, "{sv}", "handle_token", g_variant_new_string(token));
    g_variant_builder_add(&opts, "{sv}", "directory", g_variant_new_boolean(TRUE));
    const char *directory = g_object_get_data(G_OBJECT(button), "directory");
    g_variant_builder_add(&opts, "{sv}", "current_folder", g_variant_new_bytestring(directory));
    g_dbus_connection_call(bus, PORTAL, DESKTOP, "org.freedesktop.portal.FileChooser", "OpenFile",
        g_variant_new("(ssa{sv})", "", "Save screenshots to", &opts), G_VARIANT_TYPE("(o)"),
        0, -1, NULL, folder_started, g_object_ref(button));
}

static void section_heading(GtkWidget *panel, const char *title) {
    GtkWidget *line = row(panel);
    settings_style(line, "section-heading");
    fuji_label(line, title, "highlight");
    GtkWidget *rule = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_valign(rule, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(line), rule, TRUE, TRUE, 0);
}

void shell_page(GtkWidget *page) {
    gtk_widget_set_name(page, "shell");
    gtk_box_set_spacing(GTK_BOX(page), 9);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_box_pack_start(GTK_BOX(page), scroll, TRUE, TRUE, 0);
    GtkWidget *panel = settings_column(scroll, 9);
    section_heading(panel, "Status bar");
    GtkWidget *overlay = gtk_overlay_new();
    gtk_container_add(GTK_CONTAINER(panel), overlay);
    shell_preview = gtk_image_new();
    gtk_container_add(GTK_CONTAINER(overlay), shell_preview);
    GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_valign(line, GTK_ALIGN_CENTER);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), line);
    fuji_label(line, "  󰋜    1   2   3   4   5     󰅶   󰂚  ", "mini");
    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_end(GTK_BOX(line), right, FALSE, FALSE, 0);
    const char *keys[] = {"bluetooth","network","volume","microphone","battery","date","clock"};
    const char *icons[] = {"  󰂯  ","  󰤨  ","  󰕾  ","  󰍬  ","  󰂀  ","  Tue 15 Dec  ","  21:35  "};
    GtkWidget *controls = row(panel);
    caption(controls, "Visible controls");
    for (guint i = 0; i < G_N_ELEMENTS(keys); i++) {
        GtkWidget *toggle = gtk_toggle_button_new_with_label(i == 5 ? "Date" : i == 6 ? "Clock" : icons[i]);
        gtk_widget_set_tooltip_text(toggle, keys[i]);
        gtk_container_add(GTK_CONTAINER(controls), toggle);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(toggle), preference(keys[i], 1));
        g_signal_connect(toggle, "toggled", G_CALLBACK(visible_control), (gpointer)keys[i]);
        GtkWidget *symbol = fuji_label(right, icons[i], "mini");
        gtk_widget_set_no_show_all(symbol, TRUE);
        g_object_bind_property(toggle, "active", symbol, "visible", G_BINDING_SYNC_CREATE);
        if (i == 6) clock_preview = symbol;
    }
    if (preference("clock-format", 24) == 12) gtk_label_set_text(GTK_LABEL(clock_preview), "  9:35 PM  ");
    fuji_label(right, "  󰐥  ", "mini");
    option(panel, "Clock format", "clock-format", 24, "24:24 hour|12:12 hour");
    option(panel, "Show levels on hover", "drawers", 1, "1:On|0:Off");
    section_heading(panel, "Session & capture");
    option(panel, "Lock after inactivity", "idle", 5, "1:1 minute|5:5 minutes|10:10 minutes|15:15 minutes|30:30 minutes|60:1 hour");
    option(panel, "Clipboard history", "clipboard", 100, "25:25 items|50:50 items|100:100 items|250:250 items|500:500 items");
    line = row(panel);
    caption(line, "Save screenshots to");
    char *file = g_build_filename(g_get_user_state_dir(), "fuji", "screenshots", NULL);
    g_autofree char *dir = NULL;
    if (!g_file_get_contents(file, &dir, NULL, NULL)) dir = g_build_filename(g_get_home_dir(), "screenshots", NULL);
    GtkWidget *folder = gtk_button_new();
    gtk_container_add(GTK_CONTAINER(line), folder);
    gtk_widget_set_hexpand(folder, FALSE);
    gtk_widget_set_size_request(folder, CHOICE_WIDTH, 36);
    GtkWidget *content = row(folder);
    GtkWidget *label = caption(content, "");
    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_MIDDLE);
    fuji_label(content, "󰉋", NULL);
    g_object_set_data(G_OBJECT(folder), "directory-label", label);
    g_object_set_data_full(G_OBJECT(folder), "path", file, g_free);
    show_folder(GTK_BUTTON(folder), dir);
    g_signal_connect(folder, "clicked", G_CALLBACK(choose_folder), NULL);
    option(panel, "Volume & brightness overlay", "osd", 0, "0:Bottom center|1:Top center|2:Center");
    option(panel, "Default notification duration", "duration", 5, "3:3 seconds|5:5 seconds|8:8 seconds|10:10 seconds");
}
