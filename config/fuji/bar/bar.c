#include "bar.h"
#include "theme.h"
#include <gtk-layer-shell.h>

GList *bars;
static GtkCssProvider *css;
static char *theme_class, *weather;

void bar_class(GtkWidget *widget, const char *name, gboolean enabled) {
    GtkStyleContext *style = gtk_widget_get_style_context(widget);
    if (enabled) gtk_style_context_add_class(style, name);
    else gtk_style_context_remove_class(style, name);
}

void bar_panel(const char *name) {
    GDBusConnection *bus = g_application_get_dbus_connection(g_application_get_default());
    g_autoptr(GDBusActionGroup) group = g_dbus_action_group_get(bus, "local.fuji.Panels", "/local/fuji/Panels");
    g_action_group_activate_action(G_ACTION_GROUP(group), "open", g_variant_new_string(name));
}

void bar_launch(const char *command, const char *option) {
    g_autofree char *cli = g_build_filename(g_get_user_config_dir(), "scripts", "fuji", NULL);
    g_autoptr(GSubprocess) child = g_subprocess_new(0, NULL, cli, command, option, NULL);
}

static void mountain_class(char **old, const char *name) {
    if (!g_strcmp0(name, *old)) return;
    for (GList *it = bars; it; it = it->next) {
        Bar *bar = it->data;
        if (*old) bar_class(bar->mountain, *old, FALSE);
        bar_class(bar->mountain, name, TRUE);
    }
    g_free(*old);
    *old = g_strdup(name);
}

void bar_weather(const char *sky) {
    mountain_class(&weather, sky);
}

static void theme_changed(const FujiTheme *theme) {
    g_autofree char *name = g_strconcat("theme-", theme->id, NULL);
    mountain_class(&theme_class, name);
    g_autofree char *file = g_build_filename(g_get_user_config_dir(), "fuji", "bar", "bar.css", NULL);
    g_autofree char *uri = g_filename_to_uri(file, NULL, NULL);
    g_autofree char *sheet = g_strdup_printf("@import url(\"%s\");\n@define-color accent #%s;\n",
                                            uri, theme->accent);
    g_autoptr(GError) error = NULL;
    if (!gtk_css_provider_load_from_data(css, sheet, -1, &error)) g_warning("%s", error->message);
}

static void menu(void) {
    bar_panel("overview");
}

static void geometry(GdkMonitor *monitor, GParamSpec *property G_GNUC_UNUSED, Bar *bar) {
    GdkRectangle area;
    gdk_monitor_get_geometry(monitor, &area);
    bar_class(bar->window, "compact", area.width < 960);
    workspaces_refresh();
}

/* Leave the gap between the islands transparent to pointer events. */
static void input_region(GtkWidget *box) {
    GtkWidget *window = gtk_widget_get_toplevel(box);
    if (!gtk_widget_get_realized(window)) return;
    cairo_region_t *region = cairo_region_create();
    g_autoptr(GList) sides = gtk_container_get_children(GTK_CONTAINER(box));
    for (GList *it = sides; it; it = it->next) {
        GtkAllocation rect;
        gtk_widget_get_allocation(it->data, &rect);
        cairo_region_union_rectangle(region, &rect);
    }
    gtk_widget_input_shape_combine_region(window, region);
    cairo_region_destroy(region);
}

static void add_output(GdkDisplay *display G_GNUC_UNUSED, GdkMonitor *monitor) {
    Bar *bar = g_new0(Bar, 1);
    bar->monitor = monitor;
    GtkWidget *w = bar->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_widget_set_name(w, "fuji-bar");
    GdkScreen *screen = gtk_widget_get_screen(w);
    gtk_widget_set_visual(w, gdk_screen_get_rgba_visual(screen));
    gtk_layer_init_for_window(GTK_WINDOW(w));
    gtk_layer_set_namespace(GTK_WINDOW(w), "fuji-bar");
    gtk_layer_set_monitor(GTK_WINDOW(w), monitor);
    gtk_layer_set_layer(GTK_WINDOW(w), GTK_LAYER_SHELL_LAYER_TOP);
    gtk_layer_set_anchor(GTK_WINDOW(w), GTK_LAYER_SHELL_EDGE_TOP, TRUE);
    gtk_layer_set_anchor(GTK_WINDOW(w), GTK_LAYER_SHELL_EDGE_LEFT, TRUE);
    gtk_layer_set_anchor(GTK_WINDOW(w), GTK_LAYER_SHELL_EDGE_RIGHT, TRUE);
    gtk_layer_auto_exclusive_zone_enable(GTK_WINDOW(w));
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(w), box);
    GtkWidget *left = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *navigation = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    bar_class(navigation, "modules-left", TRUE);
    gtk_container_add(GTK_CONTAINER(left), navigation);
    bar_class(right, "modules-right", TRUE);
    gtk_box_pack_start(GTK_BOX(box), left, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(box), right, FALSE, FALSE, 0);
    bar->mountain = gtk_button_new_with_label(" ");
    gtk_widget_set_name(bar->mountain, "custom-fuji");
    bar_class(bar->mountain, theme_class, TRUE);
    if (weather) bar_class(bar->mountain, weather, TRUE);
    g_signal_connect(bar->mountain, "clicked", G_CALLBACK(menu), NULL);
    gtk_container_add(GTK_CONTAINER(navigation), bar->mountain);
    bar->workspaces = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_name(bar->workspaces, "workspaces");
    gtk_container_add(GTK_CONTAINER(navigation), bar->workspaces);
    modes_attach(bar, left);
    bar->tray = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_name(bar->tray, "tray");
    gtk_container_add(GTK_CONTAINER(right), bar->tray);
    tray_attach(bar->tray);
    status_attach(bar, right);
    bars = g_list_append(bars, bar);
    g_signal_connect(box, "size-allocate", G_CALLBACK(input_region), NULL);
    g_signal_connect_swapped(w, "map", G_CALLBACK(input_region), box);
    g_signal_connect(monitor, "notify::geometry", G_CALLBACK(geometry), bar);
    geometry(monitor, NULL, bar);
    gtk_widget_show_all(w);
}

static void remove_output(GdkDisplay *display G_GNUC_UNUSED, GdkMonitor *monitor) {
    for (GList *it = bars; it; it = it->next) {
        Bar *bar = it->data;
        if (bar->monitor != monitor) continue;
        g_signal_handlers_disconnect_by_data(monitor, bar);
        bars = g_list_delete_link(bars, it);
        gtk_widget_destroy(bar->window);
        g_free(bar);
        break;
    }
    workspaces_refresh();
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    if (!gtk_layer_is_supported() || !g_getenv("HYPRLAND_INSTANCE_SIGNATURE")) return 1;
    g_autoptr(GApplication) app = g_application_new("local.fuji.Bar", G_APPLICATION_DEFAULT_FLAGS);
    if (!g_application_register(app, NULL, NULL)) return 1;
    if (g_application_get_is_remote(app)) return 0;
    GdkDisplay *display = gdk_display_get_default();
    css = gtk_css_provider_new();
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css),
                                              GTK_STYLE_PROVIDER_PRIORITY_USER + 1);
    fuji_watch_theme(G_OBJECT(display), theme_changed);
    workspaces_start();
    tray_start();
    status_start();
    g_signal_connect(display, "monitor-added", G_CALLBACK(add_output), NULL);
    g_signal_connect(display, "monitor-removed", G_CALLBACK(remove_output), NULL);
    for (int i = 0; i < gdk_display_get_n_monitors(display); i++)
        add_output(display, gdk_display_get_monitor(display, i));
    gtk_main();
    return 0;
}
