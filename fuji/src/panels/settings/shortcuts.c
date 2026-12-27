#include "settings.h"

static GtkWidget *shortcut_list;

static void filter_shortcuts(GtkEntry *entry) {
    g_autofree char *query = g_ascii_strdown(gtk_entry_get_text(entry), -1);
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(shortcut_list));
    for (GList *it = children; it; it = it->next)
        gtk_widget_set_visible(it->data, strstr(g_object_get_data(it->data, "keywords"), query) != NULL);
}

void shortcuts_page(GtkWidget *panel) {
    const char *bindings[][3] = {
        {"Settings","Super + ,"},{"Search settings","Ctrl + K"},{"Launcher","Super + S"},
        {"Sound","Super + A"},{"Network","Super + W"},{"Bluetooth","Super + Shift + B"},
        {"Battery & power","Super + Shift + P"},{"Themes","Super + Shift + T"},
        {"Notifications","Super + N"},{"Clipboard","Super + Shift + V"},{"Lock","Super + Shift + L"},
        {"Calendar","Super + Shift + C"},{"Media","Super + Shift + M"},{"Session","Super + Shift + Q"},
        {"Observatory","Super + P"},{"Screenshot region","Print"},{"Screenshot screen","Super + Print"},
        {"Screenshot window","Shift + Print"},{"Close","Esc / Super + Q"},
        {"Restart Fuji Shell","Super + Shift + R"},
        {"Build and restart Fuji Shell","Super + Ctrl + Shift + R","dev"}
    };
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Filter shortcuts");
    gtk_container_add(GTK_CONTAINER(panel), entry);
    shortcut_list = device_list(panel);
    gtk_box_set_spacing(GTK_BOX(shortcut_list), 0);
    gtk_widget_set_vexpand(shortcut_list, TRUE);
    g_autofree char *makefile = g_build_filename(g_get_user_data_dir(), "fuji", "Makefile", NULL);
    for (guint i = 0; i < G_N_ELEMENTS(bindings); i++) {
        if (bindings[i][2] && !g_file_test(makefile, G_FILE_TEST_IS_REGULAR)) continue;
        GtkWidget *line = row(shortcut_list);
        settings_style(line, "binding");
        caption(line, bindings[i][0]);
        fuji_label(line, bindings[i][1], "highlight");
        g_autofree char *text = g_strjoin(" ", bindings[i][0], bindings[i][1], NULL);
        g_object_set_data_full(G_OBJECT(line), "keywords", g_ascii_strdown(text, -1), g_free);
    }
    g_signal_connect(entry, "changed", G_CALLBACK(filter_shortcuts), NULL);
}
