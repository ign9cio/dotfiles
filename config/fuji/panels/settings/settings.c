#include "settings.h"
#include "preferences.h"

Overview overview_controls;
static GtkWidget *stack, *search, *banner, *theme_title, *themes, *active_theme;
static GtkWidget *nav[PAGE_COUNT], *panels[PAGE_COUNT], *messages[PAGE_COUNT];
static GtkWidget *preview, *clock_preview, *shortcut_list, *shortcut_hint;
static SettingsPage current;
static char *theme_id;

static const struct {
    const char *id, *title, *icon, *keywords;
    void (*build)(GtkWidget *);
} pages[] = {
    {"overview", "Overview", "󰕮", "quick stay awake do not disturb dnd", NULL},
    {"network", "Network", "󰤨", "wifi wi-fi ethernet interfaces saved", network_page},
    {"bluetooth", "Bluetooth", "󰂯", "devices pair discovery", bluetooth_page},
    {"audio", "Sound", "󰕾", "audio volume input output microphone mixer profiles", audio_page},
    {"power", "Battery & power", "󰁹", "health charge saver profiles", power_page},
    {"appearance", "Appearance", "󰸉", "wallpaper themes palette accent", NULL},
    {"shell", "Shell", "󰍹", "bar clock date drawers lock idle clipboard screenshot osd notifications", NULL},
    {"shortcuts", "Shortcuts", "󰌌", "keyboard bindings", NULL},
};

static void select_page(SettingsPage page);

static const char *const hints[PAGE_COUNT] = {
    [OVERVIEW] = "Ctrl K  Search     Alt ← →  Pages",
    [NETWORK_PAGE] = "1–3  Sections     ↑ ↓  Navigate     Enter  Select",
    [BLUETOOTH_PAGE] = "Tab  Navigate     Enter  Select",
    [AUDIO_PAGE] = "Tab  Navigate     ← →  Level     1–4  Sections",
    [POWER_PAGE] = "← →  Choose profile     Enter  Apply",
    [APPEARANCE] = "← ↑ ↓ →  Navigate     Enter  Apply theme",
    [SHELL] = "Tab  Navigate     Space  Select",
    [SHORTCUTS] = "Ctrl K  Search settings     Alt ← →  Pages",
};

static GtkWidget *column(GtkWidget *parent, int spacing) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, spacing);
    gtk_container_add(GTK_CONTAINER(parent), box);
    return box;
}

static void style(GtkWidget *widget, const char *name) {
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), name);
}

void page_status(SettingsPage page, const char *message) {
    if (!window) return;
    gtk_label_set_text(GTK_LABEL(messages[page]), message);
    gtk_widget_set_visible(messages[page], *message != 0);
}

static void navigate(GtkButton *button G_GNUC_UNUSED, gpointer data) {
    select_page(GPOINTER_TO_UINT(data));
}

static GtkWidget *link_to(GtkWidget *parent, SettingsPage page, const char *title) {
    GtkWidget *link = button(parent, title, G_CALLBACK(navigate), GUINT_TO_POINTER(page));
    style(link, "jump");
    gtk_label_set_xalign(GTK_LABEL(gtk_bin_get_child(GTK_BIN(link))), 0);
    return link;
}

static GtkWidget *tile(GtkWidget *parent) {
    GtkWidget *box = column(parent, 9);
    style(box, "tile");
    return box;
}

static GtkWidget *radio_tile(GtkWidget *parent, SettingsPage page, GtkWidget **description) {
    GtkWidget *box = tile(parent), *line = row(box);
    g_autofree char *name = g_strdup_printf("%s   %s    󰅂", pages[page].icon, pages[page].title);
    gtk_widget_set_hexpand(link_to(line, page, name), TRUE);
    GtkWidget *toggle = gtk_switch_new();
    gtk_widget_set_sensitive(toggle, FALSE);
    gtk_widget_set_tooltip_text(toggle, page == NETWORK_PAGE ? "Toggle Wi-Fi" : "Toggle Bluetooth");
    gtk_container_add(GTK_CONTAINER(line), toggle);
    *description = caption(box, "Unavailable");
    style(*description, "muted");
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

static void overview(GtkWidget *panel) {
    Overview *o = &overview_controls;
    GtkWidget *heading = panel_header(panel, "overview", 0);
    theme_title = fuji_label(heading, "", "highlight");
    gtk_label_set_xalign(GTK_LABEL(theme_title), 1);
    style(theme_title, "highlight");
    GtkWidget *pair = row(panel);
    gtk_box_set_homogeneous(GTK_BOX(pair), TRUE);
    o->wifi = radio_tile(pair, NETWORK_PAGE, &o->network);
    o->radio = radio_tile(pair, BLUETOOTH_PAGE, &o->devices);
    GtkWidget *audio = tile(panel);
    for (int i = 0; i < 2; i++) {
        GtkWidget *line = row(audio);
        GtkWidget *link = link_to(line, AUDIO_PAGE, i ? "󰍬   Microphone  󰅂" : "󰕾   Output      󰅂");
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
    link_to(line, POWER_PAGE, "󰁹   Battery & power    󰅂");
    o->battery = fuji_label(line, "—", "highlight");
    o->estimate = fuji_label(line, "", "muted");
    o->profiles = row(battery);
    gtk_box_set_homogeneous(GTK_BOX(o->profiles), TRUE);
    fuji_label(panel, "MODES", "highlight");
    pair = row(panel);
    gtk_box_set_homogeneous(GTK_BOX(pair), TRUE);
    mode(pair, "󰅶   Stay awake", "Bar", "service.awake");
    mode(pair, "󰂚   Do not disturb", "Notifications", "service.dnd");
}

static void mark_theme(void) {
    if (!themes) return;
    g_autoptr(GList) buttons = gtk_container_get_children(GTK_CONTAINER(themes));
    for (GList *it = buttons; it; it = it->next) {
        GtkWidget *button = it->data;
        GtkLabel *mark = g_object_get_data(G_OBJECT(button), "mark");
        gboolean active = !g_strcmp0(gtk_widget_get_name(button), theme_id);
        gtk_label_set_text(mark, active ? "✓" : "▰");
        if (active) {
            active_theme = button;
            style(button, "current");
        } else gtk_style_context_remove_class(gtk_widget_get_style_context(button), "current");
    }
}

static void restyle(const FujiTheme *theme) {
    fuji_style(window, theme);
    g_free(theme_id);
    theme_id = g_strdup(theme->id);
    /* Decode once at the widest crop's pixel width; retain only the two strips. */
    const int strip_width = 684;
    g_autofree char *path = g_strdup_printf("%s/fuji/views/%s.jpg", g_get_user_config_dir(), theme->id);
    g_autoptr(GdkPixbuf) wallpaper = gdk_pixbuf_new_from_file_at_scale(path, 2 * strip_width, -1, TRUE, NULL);
    fuji_banner(banner, wallpaper, 202, 101);
    fuji_banner(preview, wallpaper, strip_width, 60);
    gtk_label_set_text(GTK_LABEL(theme_title), theme->title);
    mark_theme();
}

static void change_theme(GtkWidget *choice) {
    const char *id = gtk_widget_get_name(choice);
    if (!g_strcmp0(id, theme_id)) return;
    g_autoptr(GError) error = NULL;
    fuji_apply_theme(id, TRUE, &error);
    page_status(APPEARANCE, error ? error->message : "");
}

enum { CHOICE_WIDTH = 210 };

static GtkWidget *choice_row(GtkWidget *box, const char *name) {
    GtkWidget *line = row(box);
    caption(line, name);
    GtkWidget *combo = gtk_combo_box_text_new();
    gtk_widget_set_size_request(combo, CHOICE_WIDTH, -1);
    gtk_container_add(GTK_CONTAINER(line), combo);
    return combo;
}

static void appearance(GtkWidget *panel) {
    GtkWidget *header = panel_header(panel, "appearance", 0);
    GtkWidget *title = fuji_label(header, "", "highlight");
    g_object_bind_property(theme_title, "label", title, "label", G_BINDING_SYNC_CREATE);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_can_focus(scroll, FALSE);
    gtk_box_pack_start(GTK_BOX(panel), scroll, TRUE, TRUE, 0);
    themes = gtk_grid_new();
    gtk_grid_set_column_homogeneous(GTK_GRID(themes), TRUE);
    gtk_grid_set_column_spacing(GTK_GRID(themes), 9);
    gtk_grid_set_row_spacing(GTK_GRID(themes), 10);
    gtk_container_add(GTK_CONTAINER(scroll), themes);
    g_autoptr(GError) error = NULL;
    g_autoptr(GPtrArray) catalog = fuji_catalog(&error);
    if (!catalog) { page_status(APPEARANCE, error->message); return; }
    for (guint i = 0; i < catalog->len; i++) {
        FujiTheme *t = catalog->pdata[i];
        GtkWidget *card = gtk_button_new();
        style(card, "print");
        gtk_widget_set_name(card, t->id);
        atk_object_set_name(gtk_widget_get_accessible(card), t->title);
        gtk_grid_attach(GTK_GRID(themes), card, i % 4, i / 4, 1, 1);
        GtkWidget *box = column(card, 0);
        GtkWidget *picture = gtk_image_new();
        g_autoptr(GdkPixbuf) thumbnail = fuji_thumbnail(t->id);
        if (thumbnail) {
            cairo_surface_t *surface = gdk_cairo_surface_create_from_pixbuf(thumbnail, 2, NULL);
            gtk_image_set_from_surface(GTK_IMAGE(picture), surface);
            cairo_surface_destroy(surface);
        }
        gtk_container_add(GTK_CONTAINER(box), picture);
        GtkWidget *line = row(box);
        gtk_box_set_spacing(GTK_BOX(line), 6);
        style(line, "caption");
        GtkWidget *mark = fuji_label(line, "", "swatch");
        gtk_widget_set_size_request(mark, 17, -1);
        g_autoptr(GtkCssProvider) color = gtk_css_provider_new();
        g_autofree char *rule = g_strdup_printf("button:not(.current) label { color: #%s; }", t->accent);
        gtk_css_provider_load_from_data(color, rule, -1, NULL);
        gtk_style_context_add_provider(gtk_widget_get_style_context(mark), GTK_STYLE_PROVIDER(color), FUJI_STYLE_PRIORITY + 1);
        g_object_set_data(G_OBJECT(card), "mark", mark);
        caption(line, t->title);
        g_signal_connect(card, "clicked", G_CALLBACK(change_theme), NULL);
    }
    mark_theme();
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
    style(line, "section-heading");
    fuji_label(line, title, "highlight");
    GtkWidget *rule = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_valign(rule, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(line), rule, TRUE, TRUE, 0);
}

static void shell(GtkWidget *page) {
    gtk_widget_set_name(page, "shell");
    gtk_box_set_spacing(GTK_BOX(page), 9);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_box_pack_start(GTK_BOX(page), scroll, TRUE, TRUE, 0);
    GtkWidget *panel = column(scroll, 9);
    section_heading(panel, "Status bar");
    GtkWidget *overlay = gtk_overlay_new();
    gtk_container_add(GTK_CONTAINER(panel), overlay);
    preview = gtk_image_new();
    gtk_container_add(GTK_CONTAINER(overlay), preview);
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

static void filter_shortcuts(GtkEntry *entry) {
    g_autofree char *query = g_ascii_strdown(gtk_entry_get_text(entry), -1);
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(shortcut_list));
    for (GList *it = children; it; it = it->next)
        gtk_widget_set_visible(it->data, strstr(g_object_get_data(it->data, "keywords"), query) != NULL);
}

static void shortcuts(GtkWidget *panel) {
    const char *bindings[][2] = {
        {"Settings","Super + ,"},{"Search settings","Ctrl + K"},{"Launcher","Super + S"},
        {"Sound","Super + A"},{"Network","Super + W"},{"Bluetooth","Super + Shift + B"},
        {"Battery & power","Super + Shift + P"},{"Themes","Super + Shift + T"},
        {"Notifications","Super + N"},{"Clipboard","Super + Shift + V"},{"Lock","Super + Shift + L"},
        {"Calendar","Super + Shift + C"},{"Media","Super + Shift + M"},{"Session","Super + Shift + Q"},
        {"Observatory","Super + P"},{"Screenshot region","Print"},{"Screenshot screen","Super + Print"},
        {"Screenshot window","Shift + Print"},{"Close","Esc / Super + Q"}
    };
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Filter shortcuts");
    gtk_container_add(GTK_CONTAINER(panel), entry);
    shortcut_list = device_list(panel);
    gtk_widget_set_vexpand(shortcut_list, TRUE);
    for (guint i = 0; i < G_N_ELEMENTS(bindings); i++) {
        GtkWidget *line = row(shortcut_list);
        style(line, "binding");
        caption(line, bindings[i][0]);
        fuji_label(line, bindings[i][1], "highlight");
        g_autofree char *text = g_strjoin(" ", bindings[i][0], bindings[i][1], NULL);
        g_object_set_data_full(G_OBJECT(line), "keywords", g_ascii_strdown(text, -1), g_free);
    }
    g_signal_connect(entry, "changed", G_CALLBACK(filter_shortcuts), NULL);
}

static void load_page(SettingsPage page) {
    if (panels[page]) return;
    GtkWidget *panel = panels[page] = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_stack_add_named(GTK_STACK(stack), panel, pages[page].id);
    gtk_widget_set_name(fuji_label(panel, pages[page].title, NULL), "title");
    messages[page] = fuji_label(NULL, "", "muted");
    gtk_label_set_ellipsize(GTK_LABEL(messages[page]), PANGO_ELLIPSIZE_END);
    gtk_widget_set_no_show_all(messages[page], TRUE);
    style(panel, "control-panel");
    if (pages[page].build) pages[page].build(panel);
    else if (page == OVERVIEW) overview(panel);
    else if (page == APPEARANCE) appearance(panel);
    else if (page == SHELL) shell(panel);
    else shortcuts(panel);
    gtk_container_add(GTK_CONTAINER(panel), messages[page]);
    gtk_widget_show_all(panel);
}

static void select_page(SettingsPage page) {
    gtk_entry_set_text(GTK_ENTRY(search), "");
    if (page == OVERVIEW)
        for (SettingsPage i = NETWORK_PAGE; i <= POWER_PAGE; i++) load_page(i);
    load_page(page);
    gtk_widget_show_all(overview_controls.profiles);
    gtk_style_context_remove_class(gtk_widget_get_style_context(nav[current]), "active");
    current = page;
    gtk_label_set_text(GTK_LABEL(shortcut_hint), hints[page]);
    style(nav[page], "active");
    gtk_stack_set_visible_child(GTK_STACK(stack), panels[page]);
    gtk_style_context_remove_class(gtk_widget_get_style_context(window), "keyboard");
    if (page == APPEARANCE && active_theme) gtk_widget_grab_focus(active_theme);
    else if (page == AUDIO_PAGE || page == NETWORK_PAGE)
        gtk_widget_child_focus(panels[page], GTK_DIR_TAB_FORWARD);
    else gtk_window_set_focus(GTK_WINDOW(window), NULL);
}

static void filter(GtkEntry *entry) {
    g_autofree char *query = g_ascii_strdown(gtk_entry_get_text(entry), -1);
    for (int i = 0; i < PAGE_COUNT; i++) {
        g_autofree char *title = g_ascii_strdown(pages[i].title, -1);
        gtk_widget_set_visible(nav[i], strstr(title, query) || strstr(pages[i].keywords, query));
    }
}

static void first_match(void) {
    for (int i = 0; i < PAGE_COUNT; i++)
        if (gtk_widget_get_visible(nav[i])) { select_page(i); return; }
}

static gboolean keys(GtkWidget *widget G_GNUC_UNUSED, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    if (current == APPEARANCE && !gtk_widget_has_focus(search) &&
        !(event->state & gtk_accelerator_get_default_mod_mask())) {
        GtkDirectionType direction;
        switch (event->keyval) {
        case GDK_KEY_h: case GDK_KEY_Left: direction = GTK_DIR_LEFT; break;
        case GDK_KEY_l: case GDK_KEY_Right: direction = GTK_DIR_RIGHT; break;
        case GDK_KEY_j: case GDK_KEY_Down: direction = GTK_DIR_DOWN; break;
        case GDK_KEY_k: case GDK_KEY_Up: direction = GTK_DIR_UP; break;
        case GDK_KEY_Return: case GDK_KEY_KP_Enter: return gtk_window_activate_focus(GTK_WINDOW(window));
        default: return FALSE;
        }
        style(window, "keyboard");
        gtk_widget_child_focus(themes, direction);
        return TRUE;
    }
    if (event->state & GDK_CONTROL_MASK && event->keyval == GDK_KEY_k) gtk_widget_grab_focus(search);
    else if ((event->state & GDK_MOD1_MASK) && (event->keyval == GDK_KEY_Left || event->keyval == GDK_KEY_Right))
        select_page((current + (event->keyval == GDK_KEY_Left ? PAGE_COUNT-1 : 1)) % PAGE_COUNT);
    else return FALSE;
    return TRUE;
}

static void build(GtkApplication *app) {
    window = fuji_window(app, "Fuji Settings", "panels/controls.css");
    gtk_window_set_default_size(GTK_WINDOW(window), 936, 588);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_widget_destroyed), &window);
    g_signal_connect(window, "key-press-event", G_CALLBACK(keys), NULL);
    GtkWidget *layout = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(window), layout);
    GtkWidget *side = column(layout, 5);
    gtk_widget_set_name(side, "sidebar");
    GtkWidget *overlay = gtk_overlay_new();
    gtk_container_add(GTK_CONTAINER(side), overlay);
    banner = gtk_image_new();
    gtk_container_add(GTK_CONTAINER(overlay), banner);
    GtkWidget *title = fuji_label(NULL, "Fuji Settings", "brand");
    gtk_widget_set_valign(title, GTK_ALIGN_END);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), title);
    search = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(search), 16);
    gtk_entry_set_placeholder_text(GTK_ENTRY(search), "Search settings");
    gtk_container_add(GTK_CONTAINER(side), search);
    for (int i = 0; i < PAGE_COUNT; i++) {
        if (i == APPEARANCE)
            gtk_container_add(GTK_CONTAINER(side), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
        g_autofree char *name = g_strdup_printf("%s   %s", pages[i].icon, pages[i].title);
        nav[i] = link_to(side, i, name);
    }
    g_signal_connect(search, "changed", G_CALLBACK(filter), NULL);
    g_signal_connect(search, "activate", G_CALLBACK(first_match), NULL);
    GtkWidget *content = column(layout, 0);
    gtk_widget_set_hexpand(content, TRUE);
    stack = gtk_stack_new();
    gtk_stack_set_homogeneous(GTK_STACK(stack), FALSE);
    gtk_box_pack_start(GTK_BOX(content), stack, TRUE, TRUE, 0);
    GtkWidget *footer = row(content);
    style(footer, "control-footer");
    gtk_widget_set_name(footer, "settings-footer");
    shortcut_hint = fuji_label(footer, "", "muted");
    gtk_widget_set_hexpand(shortcut_hint, TRUE);
    fuji_label(footer, "Esc  Close", "muted");
    load_page(OVERVIEW);
    load_page(SHELL);
    fuji_watch_theme(G_OBJECT(window), restyle);
    gtk_widget_show_all(layout);
}

static int command(GApplication *app, GApplicationCommandLine *cmd, gpointer unused G_GNUC_UNUSED) {
    int argc;
    g_auto(GStrv) argv = g_application_command_line_get_arguments(cmd, &argc);
    const char *id = argc > 1 ? argv[1] : "overview";
    for (int i = 0; i < PAGE_COUNT; i++) {
        if (!g_str_equal(id, pages[i].id)) continue;
        if (window && current == (SettingsPage)i && gtk_window_is_active(GTK_WINDOW(window))) {
            gtk_window_close(GTK_WINDOW(window));
            return 0;
        }
        if (!window) build(GTK_APPLICATION(app));
        select_page(i);
        gtk_window_present(GTK_WINDOW(window));
        return 0;
    }
    g_application_command_line_printerr(cmd, "Unknown settings page: %s\n", id);
    return 1;
}

int main(int argc, char **argv) {
    if (argc == 2 && g_str_equal(argv[1], "--cache")) {
        g_autoptr(GPtrArray) catalog = fuji_catalog(NULL);
        if (!catalog) return 1;
        for (guint i = 0; i < catalog->len; i++) {
            FujiTheme *theme = catalog->pdata[i];
            g_autoptr(GdkPixbuf) image = fuji_thumbnail(theme->id);
            if (!image) g_printerr("Cannot preview %s\n", theme->id);
        }
        return 0;
    }
    if (argc == 3 && g_str_equal(argv[2], "toggle")) {
        if (g_str_equal(argv[1], "network")) return network_toggle();
        if (g_str_equal(argv[1], "bluetooth")) return bluetooth_toggle();
        return 1;
    }
    g_set_prgname("fuji-controls");
    g_autoptr(GtkApplication) app = gtk_application_new("local.fuji.Settings", G_APPLICATION_HANDLES_COMMAND_LINE);
    g_signal_connect(app, "command-line", G_CALLBACK(command), NULL);
    return g_application_run(G_APPLICATION(app), argc, argv);
}
