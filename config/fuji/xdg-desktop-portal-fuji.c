#include "portal.h"
#include <gdk/gdkwayland.h>

#define IMPL "org.freedesktop.impl.portal."
#define PATH "/org/freedesktop/portal/desktop"
#define APPEARANCE "org.freedesktop.appearance"

static GDBusConnection *bus;
static GHashTable *requests;
static GDBusNodeInfo *request_xml;
static GtkCssProvider *css;
static GVariant *accent;
static const char *highlight;
static char *broker;

const char *option(Request *r, const char *key, const char *fallback) {
    const char *value;
    return g_variant_lookup(r->options, key, "&s", &value) && *value ? value : fallback;
}

gboolean flag(Request *r, const char *key, gboolean fallback) {
    gboolean value;
    return g_variant_lookup(r->options, key, "b", &value) ? value : fallback;
}

static void style(GtkWidget *window) {
    GtkStyleContext *ctx = gtk_widget_get_style_context(window);
    gtk_style_context_remove_class(ctx, "solid");
    gtk_style_context_remove_class(ctx, "inlay");
    gtk_style_context_add_class(ctx, highlight);
}

static void theme(const FujiTheme *t) {
    highlight = g_intern_string(t->highlight);
    guint rgb = g_ascii_strtoull(t->accent, NULL, 16);
    GVariant *color = g_variant_ref_sink(g_variant_new("(ddd)", (rgb >> 16)/255.,
        ((rgb >> 8) & 255)/255., (rgb & 255)/255.));
    if (accent && !g_variant_equal(accent, color))
        g_dbus_connection_emit_signal(bus, NULL, PATH, IMPL "Settings", "SettingChanged",
            g_variant_new("(ssv)", APPEARANCE, "accent-color", color), NULL);
    g_clear_pointer(&accent, g_variant_unref);
    accent = color;
    g_autofree char *path = g_build_filename(g_get_user_config_dir(), "fuji", "portal.css", NULL);
    g_autofree char *sheet = NULL;
    if (!g_file_get_contents(path, &sheet, NULL, NULL)) return;
    g_autofree char *rules = g_strdup_printf("@define-color accent #%s;\n%s", t->accent, sheet);
    gtk_css_provider_load_from_data(css, rules, -1, NULL);
    GHashTableIter iter;
    gpointer data;
    g_hash_table_iter_init(&iter, requests);
    while (g_hash_table_iter_next(&iter, NULL, &data)) {
        Request *r = data;
        if (r->window) style(r->window);
        if (r->confirm) style(r->confirm);
    }
}

/* The broker merges these keys with GTK's contrast and toolkit settings. */
static void settings(GDBusMethodInvocation *call, const char *method, GVariant *args) {
    const char *ns, *key;
    g_autoptr(GVariant) dark = g_variant_ref_sink(g_variant_new_uint32(1));
    if (g_str_equal(method, "Read")) {
        g_variant_get(args, "(&s&s)", &ns, &key);
        if (g_str_equal(ns, APPEARANCE) &&
            (g_str_equal(key, "accent-color") || g_str_equal(key, "color-scheme")))
            g_dbus_method_invocation_return_value(call, g_variant_new("(v)",
                g_str_equal(key, "accent-color") ? accent : dark));
        else g_dbus_method_invocation_return_dbus_error(call, "org.freedesktop.portal.Error.NotFound", "Unknown setting");
        return;
    }
    g_autoptr(GVariant) names = g_variant_get_child_value(args, 0);
    gboolean include = !g_variant_n_children(names);
    GVariantIter iter;
    g_variant_iter_init(&iter, names);
    while (g_variant_iter_next(&iter, "&s", &ns))
        include |= !*ns || g_pattern_match_simple(ns, APPEARANCE);
    GVariantBuilder out;
    g_variant_builder_init(&out, G_VARIANT_TYPE("a{sa{sv}}"));
    if (include) {
        GVariantBuilder values;
        g_variant_builder_init(&values, G_VARIANT_TYPE_VARDICT);
        g_variant_builder_add(&values, "{sv}", "accent-color", accent);
        g_variant_builder_add(&values, "{sv}", "color-scheme", dark);
        g_variant_builder_add(&out, "{sa{sv}}", APPEARANCE, &values);
    }
    g_dbus_method_invocation_return_value(call, g_variant_new("(a{sa{sv}})", &out));
}

void finish_request(Request *r, guint response, GVariant *results) {
    g_hash_table_remove(requests, r->path);
    if (r->registration) g_dbus_connection_unregister_object(bus, r->registration);
    if (r->printing) {
        g_cancellable_cancel(r->printing);
        g_object_unref(r->printing);
    }
    if (r->confirm) gtk_widget_destroy(r->confirm);
    if (r->window) gtk_widget_destroy(r->window);
    g_free(r->destination);
    if (!results) results = g_variant_new_array(G_VARIANT_TYPE("{sv}"), NULL, 0);
    g_dbus_method_invocation_return_value(r->call, g_variant_new("(u@a{sv})", response, results));
    g_variant_unref(r->options);
    g_free(r);
}

static void response(GtkDialog *dialog G_GNUC_UNUSED, int id, Request *r) {
    if (id != GTK_RESPONSE_ACCEPT && id != GTK_RESPONSE_OK) {
        finish_request(r, 1, NULL);
        return;
    }
    GVariantBuilder out;
    g_variant_builder_init(&out, G_VARIANT_TYPE_VARDICT);
    gboolean ok = r->accept(r, &out);
    if (r->confirm || r->printing) {
        g_variant_builder_clear(&out);
        return;
    }
    if (ok && r->choices) {
        GVariantBuilder choices;
        g_variant_builder_init(&choices, G_VARIANT_TYPE("a(ss)"));
        g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(r->choices));
        for (GList *it = children; it; it = it->next) {
            GtkWidget *widget = it->data;
            const char *key = g_object_get_data(G_OBJECT(widget), "key");
            if (!key) continue;
            const char *value = GTK_IS_COMBO_BOX(widget) ? gtk_combo_box_get_active_id(GTK_COMBO_BOX(widget)) :
                gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget)) ? "true" : "false";
            g_variant_builder_add(&choices, "(ss)", key, value ? value : "");
        }
        g_variant_builder_add(&out, "{sv}", "choices", g_variant_builder_end(&choices));
    }
    if (!ok) g_variant_builder_clear(&out);
    finish_request(r, ok ? 0 : 2, ok ? g_variant_builder_end(&out) : NULL);
}

static gboolean keypress(GtkWidget *window, GdkEventKey *event) {
    if (event->keyval != GDK_KEY_Escape) return FALSE;
    gtk_dialog_response(GTK_DIALOG(window), GTK_RESPONSE_CANCEL);
    return TRUE;
}

static void dispatch(GDBusConnection *conn G_GNUC_UNUSED, const char *sender, const char *path,
                     const char *iface, const char *method, GVariant *args,
                     GDBusMethodInvocation *call, gpointer unused G_GNUC_UNUSED);
static const GDBusInterfaceVTable methods = {.method_call = dispatch};

static void dispatch(GDBusConnection *conn G_GNUC_UNUSED, const char *sender, const char *path,
                     const char *iface, const char *method, GVariant *args,
                     GDBusMethodInvocation *call, gpointer unused G_GNUC_UNUSED) {
    if (g_strcmp0(sender, broker)) {
        g_dbus_method_invocation_return_error(call, G_DBUS_ERROR, G_DBUS_ERROR_ACCESS_DENIED, "Broker only");
        return;
    }
    if (g_str_equal(iface, IMPL "Settings")) return settings(call, method, args);
    if (g_str_equal(method, "RequestInstallToken")) {
        /* Never grant unattended installation. */
        g_dbus_method_invocation_return_value(call, g_variant_new("(u)", 1));
        return;
    }
    if (g_str_equal(method, "Close")) {
        Request *r = g_hash_table_lookup(requests, path);
        if (r) finish_request(r, 1, NULL);
        g_dbus_method_invocation_return_value(call, NULL);
        return;
    }
    g_variant_get_child(args, 0, "&o", &path);
    if (g_str_equal(method, "UpdateChoices")) {
        Request *r = g_hash_table_lookup(requests, path);
        g_autoptr(GVariant) apps = g_variant_get_child_value(args, 1);
        if (r && r->list) update_apps(r, apps);
        g_dbus_method_invocation_return_value(call, NULL);
        return;
    }
    Request *r = g_new0(Request, 1);
    r->call = call;
    r->path = path;
    r->args = args; /* borrowed until the invocation is answered */
    r->method = g_dbus_method_invocation_get_method_name(call);
    r->options = g_variant_get_child_value(args, g_variant_n_children(args)-1);
    const char *parent;
    g_variant_get_child(args, 1, "&s", &r->app);
    g_variant_get_child(args, 2, "&s", &parent);
    r->registration = g_dbus_connection_register_object(bus, path, request_xml->interfaces[0],
                                                         &methods, NULL, NULL, NULL);
    if (!r->registration) {
        g_variant_unref(r->options);
        g_free(r);
        g_dbus_method_invocation_return_error(call, G_DBUS_ERROR, G_DBUS_ERROR_INVALID_ARGS, "Duplicate handle");
        return;
    }
    g_hash_table_insert(requests, (char *)path, r);
    if (g_str_equal(iface, IMPL "FileChooser") || g_str_equal(iface, IMPL "Print")) {
        const char *title;
        g_variant_get_child(args, 3, "&s", &title);
        if (g_str_equal(iface, IMPL "Print")) {
            if (!print_dialog(r, title)) return;
        } else file_dialog(r, title);
    } else prompt_dialog(r);
    GtkWindow *window = GTK_WINDOW(r->window);
    gtk_window_set_modal(window, flag(r, "modal", TRUE));
    gtk_window_set_decorated(window, FALSE);
    style(r->window);
    g_signal_connect(window, "response", G_CALLBACK(response), r);
    g_signal_connect(window, "key-press-event", G_CALLBACK(keypress), NULL);
    gtk_widget_realize(r->window);
    GdkWindow *surface = gtk_widget_get_window(r->window);
    if (GDK_IS_WAYLAND_WINDOW(surface) && g_str_has_prefix(parent, "wayland:") && parent[8])
        gdk_wayland_window_set_transient_for_exported(surface, (char *)parent+8);
    gtk_window_present(window);
}

static GVariant *property(GDBusConnection *c G_GNUC_UNUSED, const char *sender G_GNUC_UNUSED,
                          const char *path G_GNUC_UNUSED, const char *iface G_GNUC_UNUSED,
                          const char *key, GError **error G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    return g_variant_new_uint32(g_str_equal(key, "SupportedLauncherTypes") ? 3 : 1);
}

static void appeared(GDBusConnection *c G_GNUC_UNUSED, const char *name G_GNUC_UNUSED,
                     const char *owner, gpointer data G_GNUC_UNUSED) {
    broker = g_strdup(owner);
}

static void vanished(GDBusConnection *c G_GNUC_UNUSED, const char *name G_GNUC_UNUSED,
                     gpointer data G_GNUC_UNUSED) {
    g_clear_pointer(&broker, g_free);
    clear_print_jobs();
    g_autoptr(GList) pending = g_hash_table_get_values(requests);
    for (GList *it = pending; it; it = it->next) finish_request(it->data, 1, NULL);
}

static GDBusNodeInfo *load(const char *name) {
    g_autofree char *path = g_strdup_printf("/usr/share/dbus-1/interfaces/" IMPL "%s.xml", name);
    g_autofree char *xml = NULL;
    GError *error = NULL;
    if (!g_file_get_contents(path, &xml, NULL, &error)) g_error("%s", error->message);
    GDBusNodeInfo *node = g_dbus_node_info_new_for_xml(xml, &error);
    if (!node) g_error("%s", error->message);
    return node;
}

int main(int argc, char **argv) {
    g_set_prgname("fuji-portal");
    gtk_init(&argc, &argv);
    g_autofree char *icons = g_build_filename(g_get_user_config_dir(), "fuji", "icons", NULL);
    gtk_icon_theme_prepend_search_path(gtk_icon_theme_get_default(), icons);
    g_object_set(gtk_settings_get_default(), "gtk-dialogs-use-header", FALSE,
                 "gtk-icon-theme-name", "Fuji", NULL);
    bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (!bus) return 1;
    requests = g_hash_table_new(g_str_hash, g_str_equal);
    request_xml = load("Request");
    css = gtk_css_provider_new();
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), FUJI_STYLE_PRIORITY);
    fuji_watch_theme(G_OBJECT(css), theme);
    static const GDBusInterfaceVTable table = {.method_call = dispatch, .get_property = property};
    const char *interfaces[] = {"Settings", "FileChooser", "Access", "AppChooser", "Account", "DynamicLauncher", "Print"};
    for (guint i = 0; i < G_N_ELEMENTS(interfaces); i++) {
        g_autoptr(GDBusNodeInfo) node = load(interfaces[i]);
        if (!g_dbus_connection_register_object(bus, PATH, node->interfaces[0], &table, NULL, NULL, NULL)) return 1;
    }
    g_bus_watch_name_on_connection(bus, "org.freedesktop.portal.Desktop", 0, appeared, vanished, NULL, NULL);
    g_bus_own_name_on_connection(bus, IMPL "desktop.fuji", 0, NULL, NULL, NULL, NULL);
    gtk_main();
    return 0;
}
