#include "panels.h"
#include "settings/settings.h"

/* Settings owns the shared screen stylesheet. Keep the two expensive windows;
 * the small ones release their subscriptions and state on close. */
static struct {
    const char *name;
    GtkWidget *(*build)(GtkApplication *);
    GtkWidget *widget;
} panels[] = {
    {"monitor", monitor_build, NULL},
    {"calendar", calendar_build, NULL},
    {"media", media_build, NULL},
    {"session", session_build, NULL},
};

static void startup(GtkApplication *app) {
    settings_build(app);
}

static gboolean open_panel(GtkApplication *app, const char *name) {
    for (guint i = 0; i < G_N_ELEMENTS(panels); ++i) {
        if (!g_str_equal(name, panels[i].name)) continue;
        GtkWidget **slot = &panels[i].widget;
        if (!*slot) {
            *slot = panels[i].build(app);
            g_signal_connect(*slot, "destroy", G_CALLBACK(gtk_widget_destroyed), slot);
        }
        if (gtk_widget_get_visible(*slot)) gtk_window_close(GTK_WINDOW(*slot));
        else gtk_window_present(GTK_WINDOW(*slot));
        return TRUE;
    }
    return settings_open(name);
}

static void open_action(GSimpleAction *action G_GNUC_UNUSED, GVariant *arg, gpointer app) {
    open_panel(app, g_variant_get_string(arg, NULL));
}

static void cancel_action(GSimpleAction *action G_GNUC_UNUSED, GVariant *arg G_GNUC_UNUSED,
                          gpointer data G_GNUC_UNUSED) {
    region_cancel();
}

static int command(GtkApplication *app, GApplicationCommandLine *cmd, gpointer unused G_GNUC_UNUSED) {
    int argc;
    g_auto(GStrv) argv = g_application_command_line_get_arguments(cmd, &argc);
    if (argc == 1) return 0;
    if (g_str_equal(argv[1], "region")) return region_select(cmd);
    return open_panel(app, argv[1]) ? 0 : 1;
}

static int cache(void) {
    g_autoptr(GPtrArray) catalog = fuji_catalog(NULL);
    if (!catalog) return 1;
    for (guint i = 0; i < catalog->len; i++) {
        FujiTheme *theme = catalog->pdata[i];
        g_autoptr(GdkPixbuf) image = fuji_thumbnail(theme->id);
        if (!image) g_printerr("Cannot preview %s\n", theme->id);
    }
    settings_artwork(fuji_selected(catalog)->id, NULL, NULL);
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 2 && g_str_equal(argv[1], "--cache")) return cache();
    if (argc == 3 && g_str_equal(argv[2], "toggle")) {
        if (g_str_equal(argv[1], "network")) return network_toggle();
        if (g_str_equal(argv[1], "bluetooth")) return bluetooth_toggle();
        return 1;
    }
    g_set_prgname("fuji-controls");
    g_autoptr(GtkApplication) app = gtk_application_new("local.fuji.Panels", G_APPLICATION_HANDLES_COMMAND_LINE);
    const GActionEntry actions[] = {
        {.name = "open", .activate = open_action, .parameter_type = "s"},
        {.name = "cancel", .activate = cancel_action},
    };
    g_action_map_add_action_entries(G_ACTION_MAP(app), actions, G_N_ELEMENTS(actions), app);
    g_signal_connect(app, "startup", G_CALLBACK(startup), NULL);
    g_signal_connect(app, "command-line", G_CALLBACK(command), NULL);
    return g_application_run(G_APPLICATION(app), argc, argv);
}
