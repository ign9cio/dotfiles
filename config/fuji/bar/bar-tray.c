#include "bar.h"
#include <libdbusmenu-gtk/menu.h>

#define WATCHER "org.kde.StatusNotifierWatcher"
#define WATCH_PATH "/StatusNotifierWatcher"
#define ITEM "org.kde.StatusNotifierItem"

typedef struct {
    char *id, *name, *path, *menu;
    guint watch, signals, properties;
    gboolean menu_only, loading, dirty;
    GCancellable *cancel;
    GVariant *values;
} Item;

static GDBusConnection *bus;
static GHashTable *items;

static void emit(const char *event, const char *id) {
    g_dbus_connection_emit_signal(bus, NULL, WATCH_PATH, WATCHER, event, g_variant_new("(s)", id), NULL);
}

static gboolean click(GtkWidget *button, GdkEventButton *event, Item *item) {
    if (event->type != GDK_BUTTON_PRESS) return TRUE;
    gboolean context = event->button == 3 || (event->button == 1 && item->menu_only);
    if (context && item->menu) {
        GtkWidget *menu = g_object_get_data(G_OBJECT(button), "menu");
        gtk_menu_popup_at_widget(GTK_MENU(menu), button, GDK_GRAVITY_SOUTH_EAST,
                                 GDK_GRAVITY_NORTH_EAST, (GdkEvent *)event);
    } else {
        const char *method = context ? "ContextMenu" : event->button == 2 ? "SecondaryActivate" : "Activate";
        g_dbus_connection_call(bus, item->name, item->path, ITEM, method,
            g_variant_new("(ii)", (int)event->x_root, (int)event->y_root), NULL, 0, -1, NULL, NULL, NULL);
    }
    return TRUE;
}

/* SNI sends network-order ARGB, whereas GdkPixbuf expects RGBA. */
static GdkPixbuf *pixmap(GVariant *values, const char *key, int size) {
    g_autoptr(GVariant) images = g_variant_lookup_value(values, key, G_VARIANT_TYPE("a(iiay)"));
    if (!images) return NULL;
    g_autoptr(GdkPixbuf) best = NULL;
    int distance = G_MAXINT;
    for (gsize i = 0; i < g_variant_n_children(images); i++) {
        int w, h;
        g_autoptr(GVariant) bytes = NULL;
        g_variant_get_child(images, i, "(ii@ay)", &w, &h, &bytes);
        if (w <= 0 || h <= 0 || w > 1024 || h > 1024 || ABS(w-size) >= distance) continue;
        gsize n;
        const guint8 *src = g_variant_get_fixed_array(bytes, &n, 1);
        if (n != (gsize)w*h*4) continue;
        distance = ABS(w-size);
        g_clear_object(&best);
        best = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, w, h);
        guint8 *dest = gdk_pixbuf_get_pixels(best);
        for (gsize j = 0; j < n; j += 4) {
            memcpy(dest+j, src+j+1, 3);
            dest[j+3] = src[j];
        }
    }
    return best ? gdk_pixbuf_scale_simple(best, size, size, GDK_INTERP_BILINEAR) : NULL;
}

static void paint(GtkWidget *box, Item *item) {
    GtkWidget *button = NULL;
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(box));
    for (GList *it = children; it; it = it->next) {
        if (g_object_get_data(it->data, "item") == item) {
            button = it->data;
            break;
        }
    }
    const char *status = NULL, *icon = NULL, *title = NULL, *directory = NULL;
    if (item->values) g_variant_lookup(item->values, "Status", "&s", &status);
    if (!item->values || !g_strcmp0(status, "Passive")) {
        if (button) gtk_widget_destroy(button);
        return;
    }
    gboolean attention = !g_strcmp0(status, "NeedsAttention");
    if (attention) g_variant_lookup(item->values, "AttentionIconName", "&s", &icon);
    if (!icon || !*icon) g_variant_lookup(item->values, "IconName", "&s", &icon);
    g_variant_lookup(item->values, "IconThemePath", "&s", &directory);
    g_variant_lookup(item->values, "Title", "&s", &title);
    g_autoptr(GVariant) tip = g_variant_lookup_value(item->values, "ToolTip", G_VARIANT_TYPE("(sa(iiay)ss)"));
    if (tip && (!title || !*title)) g_variant_get_child(tip, 2, "&s", &title);
    if (!title || !*title) g_variant_lookup(item->values, "Id", "&s", &title);

    if (!button) {
        button = gtk_button_new();
        gtk_container_add(GTK_CONTAINER(box), button);
        g_object_set_data(G_OBJECT(button), "item", item);
        g_signal_connect(button, "button-press-event", G_CALLBACK(click), item);
    }
    gtk_widget_set_tooltip_text(button, title);
    GtkWidget *old = gtk_bin_get_child(GTK_BIN(button));
    if (old) gtk_widget_destroy(old);
    int scale = gtk_widget_get_scale_factor(box);
    int size = 14 * scale;
    g_autoptr(GdkPixbuf) image = NULL;
    if (icon && *icon) {
        if (g_path_is_absolute(icon))
            image = gdk_pixbuf_new_from_file_at_scale(icon, size, size, TRUE, NULL);
        else {
            g_autoptr(GtkIconTheme) custom = NULL;
            if (directory && *directory) {
                custom = gtk_icon_theme_new();
                gtk_icon_theme_prepend_search_path(custom, directory);
            }
            image = gtk_icon_theme_load_icon(custom ? custom : gtk_icon_theme_get_default(), icon, size,
                                             GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
        }
    }
    if (!image && attention) image = pixmap(item->values, "AttentionIconPixmap", size);
    if (!image) image = pixmap(item->values, "IconPixmap", size);
    if (image) {
        cairo_surface_t *surface = gdk_cairo_surface_create_from_pixbuf(image, scale, NULL);
        gtk_container_add(GTK_CONTAINER(button), gtk_image_new_from_surface(surface));
        cairo_surface_destroy(surface);
    } else gtk_container_add(GTK_CONTAINER(button), gtk_image_new_from_icon_name("application-x-executable-symbolic", GTK_ICON_SIZE_MENU));
    if (g_strcmp0(g_object_get_data(G_OBJECT(button), "menu-path"), item->menu)) {
        GtkWidget *menu = g_object_get_data(G_OBJECT(button), "menu");
        if (menu) gtk_widget_destroy(menu);
        menu = item->menu ? GTK_WIDGET(dbusmenu_gtkmenu_new(item->name, item->menu)) : NULL;
        if (menu) {
            g_autoptr(GtkAccelGroup) shortcuts = gtk_accel_group_new();
            gtk_menu_set_accel_group(GTK_MENU(menu), shortcuts);
            dbusmenu_gtkclient_set_accel_group(dbusmenu_gtkmenu_get_client(DBUSMENU_GTKMENU(menu)), shortcuts);
            gtk_menu_attach_to_widget(GTK_MENU(menu), button, NULL);
        }
        g_object_set_data(G_OBJECT(button), "menu", menu);
        g_object_set_data_full(G_OBJECT(button), "menu-path", g_strdup(item->menu), g_free);
    }
    gtk_widget_show_all(button);
}

void tray_attach(GtkWidget *box) {
    GHashTableIter iter;
    gpointer value;
    g_hash_table_iter_init(&iter, items);
    while (g_hash_table_iter_next(&iter, NULL, &value)) paint(box, value);
}

static void refresh(Item *item);

static void received(GObject *source G_GNUC_UNUSED, GAsyncResult *res, gpointer data) {
    g_autofree char *id = data;
    g_autoptr(GVariant) reply = g_dbus_connection_call_finish(bus, res, NULL);
    Item *item = g_hash_table_lookup(items, id);
    if (!item || g_task_get_cancellable(G_TASK(res)) != item->cancel) return;
    item->loading = FALSE;
    if (reply) {
        g_clear_pointer(&item->values, g_variant_unref);
        item->values = g_variant_get_child_value(reply, 0);
        g_clear_pointer(&item->menu, g_free);
        g_variant_lookup(item->values, "Menu", "o", &item->menu);
        if (!g_strcmp0(item->menu, "/") || !g_strcmp0(item->menu, "/NO_DBUSMENU"))
            g_clear_pointer(&item->menu, g_free);
        g_variant_lookup(item->values, "ItemIsMenu", "b", &item->menu_only);
        for (GList *it = bars; it; it = it->next) paint(((Bar *)it->data)->tray, item);
    }
    if (item->dirty) refresh(item);
}

static void refresh(Item *item) {
    if (item->loading) { item->dirty = TRUE; return; }
    item->dirty = FALSE;
    item->loading = TRUE;
    g_dbus_connection_call(bus, item->name, item->path, "org.freedesktop.DBus.Properties", "GetAll",
        g_variant_new("(s)", ITEM), G_VARIANT_TYPE("(a{sv})"), 0, 3000, item->cancel, received, g_strdup(item->id));
}

static void changed(GDBusConnection *c G_GNUC_UNUSED, const char *sender G_GNUC_UNUSED,
                    const char *path G_GNUC_UNUSED, const char *iface G_GNUC_UNUSED,
                    const char *signal G_GNUC_UNUSED, GVariant *params G_GNUC_UNUSED, gpointer data) {
    refresh(data);
}

static void removed(GDBusConnection *c G_GNUC_UNUSED, const char *name G_GNUC_UNUSED, gpointer data) {
    Item *item = data;
    emit("StatusNotifierItemUnregistered", item->id);
    g_hash_table_remove(items, item->id);
    g_bus_unwatch_name(item->watch);
    g_dbus_connection_signal_unsubscribe(bus, item->signals);
    g_dbus_connection_signal_unsubscribe(bus, item->properties);
    g_cancellable_cancel(item->cancel);
    g_object_unref(item->cancel);
    g_clear_pointer(&item->values, g_variant_unref);
    for (GList *it = bars; it; it = it->next) paint(((Bar *)it->data)->tray, item);
    g_free(item->id);
    g_free(item->name);
    g_free(item->path);
    g_free(item->menu);
    g_free(item);
}

static void add(const char *name, const char *path) {
    if (!g_dbus_is_name(name) || !g_variant_is_object_path(path)) return;
    g_autofree char *id = g_strconcat(name, path, NULL);
    if (g_hash_table_contains(items, id)) return;
    Item *item = g_new0(Item, 1);
    item->id = g_steal_pointer(&id);
    item->name = g_strdup(name);
    item->path = g_strdup(path);
    item->cancel = g_cancellable_new();
    g_hash_table_insert(items, item->id, item);
    item->watch = g_bus_watch_name_on_connection(bus, name, 0, NULL, removed, item, NULL);
    item->signals = g_dbus_connection_signal_subscribe(bus, name, ITEM, NULL, path, NULL, 0, changed, item, NULL);
    item->properties = g_dbus_connection_signal_subscribe(bus, name, "org.freedesktop.DBus.Properties",
        "PropertiesChanged", path, ITEM, 0, changed, item, NULL);
    refresh(item);
    emit("StatusNotifierItemRegistered", item->id);
}

static void registration(GDBusConnection *c G_GNUC_UNUSED, const char *sender, const char *path G_GNUC_UNUSED,
                         const char *iface G_GNUC_UNUSED, const char *method, GVariant *args,
                         GDBusMethodInvocation *invocation, gpointer data G_GNUC_UNUSED) {
    const char *value;
    g_variant_get(args, "(&s)", &value);
    if (g_str_equal(method, "RegisterStatusNotifierItem")) {
        if (*value == '/') add(sender, value);
        else add(value, "/StatusNotifierItem");
    }
    g_dbus_method_invocation_return_value(invocation, NULL);
}

static GVariant *property(GDBusConnection *c G_GNUC_UNUSED, const char *sender G_GNUC_UNUSED,
                          const char *path G_GNUC_UNUSED, const char *iface G_GNUC_UNUSED,
                          const char *name, GError **error G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    if (g_str_equal(name, "ProtocolVersion")) return g_variant_new_int32(0);
    if (g_str_equal(name, "IsStatusNotifierHostRegistered")) return g_variant_new_boolean(TRUE);
    g_autofree gpointer *ids = g_hash_table_get_keys_as_array(items, NULL);
    return g_variant_new_strv((const char *const *)ids, -1);
}

static void acquired(GDBusConnection *c, const char *name G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    /* Recover already running clients that only registered once. */
    g_autoptr(GVariant) reply = g_dbus_connection_call_sync(c, "org.freedesktop.DBus", "/org/freedesktop/DBus",
        "org.freedesktop.DBus", "ListNames", NULL, G_VARIANT_TYPE("(as)"), 0, 1000, NULL, NULL);
    if (!reply) return;
    g_auto(GStrv) names = NULL;
    g_variant_get(reply, "(^as)", &names);
    for (int i = 0; names[i]; i++)
        if (g_str_has_prefix(names[i], "org.freedesktop.StatusNotifierItem-") ||
            g_str_has_prefix(names[i], "org.kde.StatusNotifierItem-")) add(names[i], "/StatusNotifierItem");
}

void tray_start(void) {
    items = g_hash_table_new(g_str_hash, g_str_equal);
    bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (!bus) g_error("No session bus");
    static const GDBusInterfaceVTable table = {.method_call = registration, .get_property = property};
    g_autoptr(GDBusNodeInfo) node = g_dbus_node_info_new_for_xml(
        "<node><interface name='" WATCHER "'>"
        "<method name='RegisterStatusNotifierItem'><arg type='s'/></method>"
        "<method name='RegisterStatusNotifierHost'><arg type='s'/></method>"
        "<property name='RegisteredStatusNotifierItems' type='as' access='read'/>"
        "<property name='IsStatusNotifierHostRegistered' type='b' access='read'/>"
        "<property name='ProtocolVersion' type='i' access='read'/>"
        "<signal name='StatusNotifierItemRegistered'><arg type='s'/></signal>"
        "<signal name='StatusNotifierItemUnregistered'><arg type='s'/></signal>"
        "<signal name='StatusNotifierHostRegistered'/></interface></node>", NULL);
    g_dbus_connection_register_object(bus, WATCH_PATH, node->interfaces[0], &table, NULL, NULL, NULL);
    g_bus_own_name_on_connection(bus, WATCHER, 0, acquired, NULL, NULL, NULL);
}
