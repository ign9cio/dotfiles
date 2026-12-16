#include "theme.h"
#include <string.h>

typedef struct {
    GFileMonitor *monitor, *font_monitor;
    char *path, *last;
    FujiFont font;
    FujiThemeChanged changed;
} ThemeWatch;

static void read_theme(ThemeWatch *watch) {
    g_autofree char *text = NULL;
    if (!g_file_get_contents(watch->path, &text, NULL, NULL)) return;
    g_strchomp(text);
    FujiFont font = fuji_read_font();
    if (g_strcmp0(text, watch->last) == 0 && watch->font.family == font.family &&
        watch->font.scale == font.scale) return;

    g_auto(GStrv) fields = g_strsplit(text, " ", 10);
    if (g_strv_length(fields) != 10) return;
    unsigned colors[5];
    for (int i = 0; i < 5; i++) {
        const char *hex = fields[i + 2];
        if (strlen(hex) != 6 || strspn(hex, "0123456789abcdefABCDEF") != 6) return;
        colors[i] = g_ascii_strtoull(hex, NULL, 16);
    }
    FujiTheme theme = {
        .id = fields[0], .accent = fields[2],
        .ink = colors[1], .sky = colors[2], .horizon = colors[3],
        .light = colors[4], .scene = fields[7],
        .crop = g_ascii_strtoull(fields[8], NULL, 10), .title = fields[9], .font = font,
    };
    g_free(watch->last);
    watch->last = g_steal_pointer(&text);
    watch->font = font;
    watch->changed(&theme);
}

static void theme_event(GFileMonitor *monitor G_GNUC_UNUSED, GFile *file G_GNUC_UNUSED,
                        GFile *other G_GNUC_UNUSED, GFileMonitorEvent event G_GNUC_UNUSED,
                        gpointer data) {
    read_theme(data);
}

static void stop_watch(gpointer data) {
    ThemeWatch *watch = data;
    g_clear_object(&watch->monitor);
    g_clear_object(&watch->font_monitor);
    g_free(watch->path);
    g_free(watch->last);
    g_free(watch);
}

void fuji_watch_theme(GObject *owner, FujiThemeChanged changed) {
    ThemeWatch *watch = g_new0(ThemeWatch, 1);
    watch->changed = changed;
    watch->path = g_build_filename(g_get_user_cache_dir(), "fuji", "active.theme", NULL);
    if (!g_file_test(watch->path, G_FILE_TEST_EXISTS)) {
        g_autoptr(GError) error = NULL;
        if (!fuji_theme_init(&error)) g_error("%s", error->message);
    }
    g_autoptr(GFile) file = g_file_new_for_path(watch->path);
    watch->monitor = g_file_monitor_file(file, G_FILE_MONITOR_NONE, NULL, NULL);
    if (watch->monitor)
        g_signal_connect(watch->monitor, "changed", G_CALLBACK(theme_event), watch);
    g_autofree char *font_path = fuji_font_path();
    g_autoptr(GFile) font = g_file_new_for_path(font_path);
    watch->font_monitor = g_file_monitor_file(font, 0, NULL, NULL);
    if (watch->font_monitor)
        g_signal_connect(watch->font_monitor, "changed", G_CALLBACK(theme_event), watch);
    g_object_set_data_full(owner, "fuji-theme", watch, stop_watch);
    read_theme(watch);
    if (!watch->last) g_error("Cannot load %s; run fuji refresh", watch->path);
}
