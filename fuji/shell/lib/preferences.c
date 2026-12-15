#include "preferences.h"

static GKeyFile *prefs;
static char *path;
static void (*notify)(void);

/* systemd removes this directory when the desktop session stops. */
char *mode_path(const char *name) {
    return g_build_filename(g_get_user_runtime_dir(), "fuji-modes", name, NULL);
}

gboolean mode_enabled(const char *name) {
    g_autofree char *path = mode_path(name);
    g_autofree char *value = NULL;
    return g_file_get_contents(path, &value, NULL, NULL) && g_str_equal(value, "on");
}

void save_mode(const char *name, gboolean enabled) {
    g_autofree char *path = mode_path(name);
    g_autoptr(GError) error = NULL;
    if (!g_file_set_contents(path, enabled ? "on" : "off", -1, &error))
        g_warning("Cannot save %s for this session: %s", name, error->message);
}

static void reload(void) {
    if (!path) path = g_build_filename(g_get_user_state_dir(), "fuji", "shell.ini", NULL);
    if (prefs) g_key_file_unref(prefs);
    prefs = g_key_file_new();
    g_key_file_load_from_file(prefs, path, 0, NULL);
    if (notify) notify();
}

int preference(const char *key, int fallback) {
    if (!prefs) reload();
    g_autoptr(GError) error = NULL;
    int value = g_key_file_get_integer(prefs, "Shell", key, &error);
    return error ? fallback : value;
}

gboolean save_preference(const char *key, int value, GError **error) {
    if (!prefs) reload();
    g_autofree char *dir = g_path_get_dirname(path);
    g_mkdir_with_parents(dir, 0700);
    g_key_file_set_integer(prefs, "Shell", key, value);
    if (g_key_file_save_to_file(prefs, path, error)) return TRUE;
    reload();
    return FALSE;
}

void watch_preferences(GObject *owner, void (*changed)(void)) {
    notify = changed;
    reload();
    g_autoptr(GFile) file = g_file_new_for_path(path);
    GFileMonitor *monitor = g_file_monitor_file(file, 0, NULL, NULL);
    if (!monitor) return;
    g_signal_connect(monitor, "changed", G_CALLBACK(reload), NULL);
    g_object_set_data_full(owner, "preferences", monitor, g_object_unref);
}
