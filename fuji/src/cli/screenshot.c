#include "actions.h"
#include <glib/gstdio.h>
#include <json-glib/json-glib.h>
#include <unistd.h>

static char *window_geometry(GError **error) {
    g_autofree char *json = NULL;
    if (!command((const char *[]){"hyprctl", "-j", "activewindow", NULL}, &json, error)) return NULL;
    g_autoptr(JsonParser) parser = json_parser_new();
    if (!json_parser_load_from_data(parser, json, -1, error)) return NULL;
    JsonNode *root = json_parser_get_root(parser);
    g_autoptr(JsonNode) at = json_path_query("$.at[*]", root, NULL);
    g_autoptr(JsonNode) size = json_path_query("$.size[*]", root, NULL);
    JsonArray *pos = json_node_get_array(at), *dim = json_node_get_array(size);
    if (json_array_get_length(pos) != 2 || json_array_get_length(dim) != 2) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND, "No active window");
        return NULL;
    }
    return g_strdup_printf("%d,%d %dx%d", (int)json_array_get_int_element(pos, 0),
        (int)json_array_get_int_element(pos, 1), (int)json_array_get_int_element(dim, 0),
        (int)json_array_get_int_element(dim, 1));
}

gboolean fuji_screenshot(const char *mode, GError **error) {
    g_autofree char *geometry = NULL;
    if (g_str_equal(mode, "region")) {
        if (!command((const char *[]){"/proc/self/exe", "region", NULL}, &geometry, error)) return FALSE;
        if (!*g_strchomp(geometry)) return FALSE;
    } else if (g_str_equal(mode, "window")) {
        geometry = window_geometry(error);
        if (!geometry) return FALSE;
    } else if (!g_str_equal(mode, "full")) return FALSE;

    g_autofree char *state = g_build_filename(g_get_user_state_dir(), "fuji", "screenshots", NULL);
    g_autofree char *saved = NULL;
    g_autofree char *fallback = g_build_filename(g_get_home_dir(), "screenshots", NULL);
    const char *dir = g_file_get_contents(state, &saved, NULL, NULL) &&
                      g_path_is_absolute(g_strchomp(saved)) ? saved : fallback;
    g_autoptr(GDateTime) now = g_date_time_new_now_local();
    g_autofree char *name = g_date_time_format(now, "screenshot-%Y-%m-%d_%H-%M-%S-XXXXXX.png");
    g_autofree char *path = g_build_filename(dir, name, NULL);
    int fd;
    if (g_mkdir_with_parents(dir, 0700) || (fd = mkstemps(path, 4)) < 0) {
        g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(errno), "%s: %s", dir, g_strerror(errno));
        return FALSE;
    }
    close(fd);
    const char *region[] = {"grim", "-g", geometry, path, NULL};
    const char *full[] = {"grim", path, NULL};
    GStatBuf st;
    if (!command(geometry ? region : full, NULL, error) || g_stat(path, &st) || !st.st_size) {
        g_unlink(path);
        if (!*error) g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "Empty screenshot");
        command((const char *[]){"notify-send", "-u", "critical", "Screenshot failed",
                                 "No image was captured", NULL}, NULL, NULL);
        return FALSE;
    }
    g_autoptr(GSubprocessLauncher) launcher = g_subprocess_launcher_new(0);
    g_subprocess_launcher_set_stdin_file_path(launcher, path);
    g_autoptr(GSubprocess) copy = g_subprocess_launcher_spawn(launcher, NULL, "wl-copy", "--type", "image/png", NULL);
    g_autofree char *hint = g_strconcat("string:image-path:", path, NULL);
    g_autofree char *location = g_strconcat("Saved in ", dir, NULL);
    command((const char *[]){"notify-send", "-a", "Screenshot", "-u", "low", "--hint", hint,
        "Screenshot saved", copy && g_subprocess_wait_check(copy, NULL, NULL) ? "Copied to clipboard" : location,
        NULL}, NULL, NULL);
    return TRUE;
}
