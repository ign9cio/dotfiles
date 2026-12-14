#include "control.h"

GtkWidget *window;
static GtkWidget *feedback;
static const char *heading;
static void (*populate)(GtkWidget *);

GtkWidget *row(GtkWidget *box) {
    GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(box), line);
    return line;
}

GtkWidget *panel_header(GtkWidget *panel, const char *name, int width) {
    gtk_window_set_default_size(GTK_WINDOW(window), width, -1);
    gtk_widget_set_name(panel, name);
    gtk_style_context_add_class(gtk_widget_get_style_context(panel), "control-panel");
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(panel));
    GtkWidget *title = g_object_ref(children->data);
    gtk_container_remove(GTK_CONTAINER(panel), title);
    GtkWidget *header = row(panel);
    gtk_box_pack_start(GTK_BOX(header), title, TRUE, TRUE, 0);
    g_object_unref(title);
    return header;
}

void panel_footer(GtkWidget *panel, const char *hint) {
    GtkWidget *footer = row(panel);
    gtk_style_context_add_class(gtk_widget_get_style_context(footer), "control-footer");
    gtk_widget_set_hexpand(fuji_label(footer, hint, "muted"), TRUE);
    fuji_label(footer, "Esc  Close", "muted");
}

GtkWidget *empty_state(const char *icon, const char *message, int size, GtkWidget **label) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, size / 4);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_vexpand(box, TRUE);
    GtkWidget *image = gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_DIALOG);
    gtk_image_set_pixel_size(GTK_IMAGE(image), size);
    gtk_style_context_add_class(gtk_widget_get_style_context(image), "off-icon");
    gtk_container_add(GTK_CONTAINER(box), image);
    GtkWidget *text = fuji_label(box, message, "muted");
    gtk_label_set_xalign(GTK_LABEL(text), .5);
    if (label) *label = text;
    return box;
}

GtkWidget *caption(GtkWidget *box, const char *text) {
    GtkWidget *label = fuji_label(box, text, NULL);
    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
    gtk_widget_set_hexpand(label, TRUE);
    return label;
}

GtkWidget *button(GtkWidget *box, const char *label, GCallback clicked, gpointer data) {
    GtkWidget *widget = gtk_button_new_with_label(label);
    gtk_container_add(GTK_CONTAINER(box), widget);
    g_signal_connect(widget, "clicked", clicked, data);
    return widget;
}

void empty_box(GtkWidget *box) {
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(box));
    for (GList *it = children; it; it = it->next) gtk_widget_destroy(it->data);
}

GtkWidget *device_list(GtkWidget *panel) {
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(scroll, -1, 310);
    gtk_container_add(GTK_CONTAINER(panel), scroll);
    GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_add(GTK_CONTAINER(scroll), list);
    return list;
}

void status(const char *message) {
    if (!window) return;
    gtk_label_set_text(GTK_LABEL(feedback), message);
    gtk_widget_set_visible(feedback, *message != 0);
}

void completed(GObject *object, GAsyncResult *result, gpointer data) {
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_proxy_call_finish(G_DBUS_PROXY(object), result, &error);
    if (error) status(error->message);
    else if (data) fuji_notify(GPOINTER_TO_INT(data));
}

/* One-shot Waybar shortcuts have no GTK main loop. Flush the notification
 * before returning to avoid losing it when the process exits. */
int toggle_radio(GDBusProxy *proxy, const char *property, FujiEvent on, FujiEvent off) {
    if (!proxy) return 1;
    g_autoptr(GVariant) value = g_dbus_proxy_get_cached_property(proxy, property);
    if (!value) return 1;
    gboolean enabled = !g_variant_get_boolean(value);
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_proxy_call_sync(proxy, "org.freedesktop.DBus.Properties.Set",
        g_variant_new("(ssv)", g_dbus_proxy_get_interface_name(proxy), property, g_variant_new_boolean(enabled)),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
    if (!reply) {
        g_printerr("%s\n", error->message);
        return 1;
    }
    g_autoptr(GDBusConnection) bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    fuji_notify(enabled ? on : off);
    if (bus) g_dbus_connection_flush_sync(bus, NULL, NULL);
    return 0;
}

static void restyle(const FujiTheme *theme) {
    fuji_style(window, theme);
}

static void activate(GtkApplication *app, gpointer unused G_GNUC_UNUSED) {
    if (window) {
        gtk_window_close(GTK_WINDOW(window));
        return;
    }
    window = fuji_window(app, heading, "controls.css");
    gtk_window_set_default_size(GTK_WINDOW(window), 500, -1);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_widget_destroyed), &window);
    GtkWidget *panel = fuji_panel(window, 14);
    gtk_widget_set_name(fuji_label(panel, heading, NULL), "title");
    feedback = fuji_label(NULL, "", "muted");
    gtk_label_set_line_wrap(GTK_LABEL(feedback), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(feedback), 48);
    gtk_label_set_line_wrap_mode(GTK_LABEL(feedback), PANGO_WRAP_WORD_CHAR);
    gtk_widget_set_no_show_all(feedback, TRUE);
    fuji_watch_theme(G_OBJECT(window), restyle);
    populate(panel);
    gtk_container_add(GTK_CONTAINER(panel), feedback);
    gtk_widget_show_all(window);
}

int control(const char *name, const char *title, void (*build)(GtkWidget *)) {
    heading = title;
    populate = build;
    g_autofree char *id = g_strconcat("local.fuji.", name, NULL);
    g_set_prgname("fuji-controls");
    g_autoptr(GtkApplication) app = gtk_application_new(id, G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    return g_application_run(G_APPLICATION(app), 0, NULL);
}
