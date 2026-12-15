#include "theme.h"
#include <errno.h>
#include <fcntl.h>
#include <glib/gstdio.h>
#include <sys/file.h>
#include <unistd.h>

typedef struct {
    FujiTheme theme;
    char **fields;
} Entry;

static void free_entry(gpointer data) {
    Entry *entry = data;
    g_strfreev(entry->fields);
    g_free(entry);
}

static gboolean color(const char *s) {
    return strlen(s) == 6 && strspn(s, "0123456789abcdefABCDEF") == 6;
}

GPtrArray *fuji_catalog(GError **error) {
    g_autofree char *path = g_build_filename(g_get_user_config_dir(), "fuji", "themes", NULL);
    g_autofree char *text = NULL;
    if (!g_file_get_contents(path, &text, NULL, error)) return NULL;
    g_autoptr(GPtrArray) entries = g_ptr_array_new_with_free_func(free_entry);
    g_auto(GStrv) lines = g_strsplit(text, "\n", -1);
    for (int i = 0; lines[i]; i++) {
        if (!*lines[i]) continue;
        g_auto(GStrv) f = g_strsplit(lines[i], " ", 9);
        guint64 crop;
        if (g_strv_length(f) != 9 || !*f[0] || f[0][strspn(f[0], "abcdefghijklmnopqrstuvwxyz0123456789-")] ||
            !color(f[1]) || !g_ascii_string_to_unsigned(f[2], 10, 0, G_MAXUINT, &crop, NULL) ||
            !color(f[3]) || !color(f[4]) || !color(f[5]) || !color(f[6]) || !*f[7] || !*f[8]) {
            g_set_error(error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA, "%s:%d: invalid theme", path, i + 1);
            return NULL;
        }
        Entry *entry = g_new0(Entry, 1);
        entry->theme = (FujiTheme){
            .id = f[0], .accent = f[1], .crop = crop, .scene = f[7], .title = f[8],
            .ink = g_ascii_strtoull(f[3], NULL, 16), .sky = g_ascii_strtoull(f[4], NULL, 16),
            .horizon = g_ascii_strtoull(f[5], NULL, 16), .light = g_ascii_strtoull(f[6], NULL, 16)
        };
        entry->fields = g_steal_pointer(&f);
        g_ptr_array_add(entries, entry);
    }
    if (!entries->len) {
        g_set_error(error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA, "%s: empty catalog", path);
        return NULL;
    }
    return g_steal_pointer(&entries);
}

static const FujiTheme *lookup(GPtrArray *entries, const char *id) {
    for (guint i = 0; i < entries->len; i++) {
        const FujiTheme *theme = entries->pdata[i];
        if (!g_strcmp0(theme->id, id)) return theme;
    }
    return NULL;
}

static char *read_state(const char *name) {
    g_autofree char *file = g_build_filename(g_get_user_state_dir(), "fuji", name, NULL);
    char *value = NULL;
    return g_file_get_contents(file, &value, NULL, NULL) ? g_strchomp(value) : NULL;
}

const FujiTheme *fuji_selected(GPtrArray *catalog) {
    static const char *legacy[] = {"first-light", "cedar-mist", "the-crossing", "offshore", "snowfall"};
    g_autofree char *saved = read_state("selection");
    const char *id = saved;
    if (saved && strstr(saved, "/fuji/views/") && g_str_has_suffix(saved, ".jpg")) {
        saved[strlen(saved) - 4] = '\0';
        id = strrchr(saved, '/') + 1;
    }
    if (id && strlen(id) == 1 && *id >= '1' && *id <= '5') id = legacy[*id - '1'];
    const FujiTheme *theme = lookup(catalog, id);
    if (!theme) theme = lookup(catalog, "first-light");
    return theme ? theme : catalog->pdata[0];
}

static gboolean publish(const char *dir, const char *name, const char *value, GError **error) {
    g_autofree char *path = g_build_filename(dir, "fuji", name, NULL);
    g_autofree char *old = NULL;
    g_autofree char *line = g_strconcat(value, "\n", NULL);
    if (g_file_get_contents(path, &old, NULL, NULL) && g_str_equal(old, line)) return TRUE;
    return g_file_set_contents_full(path, line, -1, G_FILE_SET_CONTENTS_CONSISTENT, 0600, error);
}

static gboolean hyprctl(const char *op, const char *arg, const char *value, GError **error) {
    g_autoptr(GSubprocess) proc = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE, error,
                                                  "hyprctl", op, arg, value, NULL);
    return proc && g_subprocess_wait_check(proc, NULL, error);
}

/* Serialize desktop changes with their snapshot so that concurrent refreshes
 * cannot restore an older wallpaper over a newly selected theme. */
static gboolean update(const char *id, const char *style, gboolean apply, gboolean notify, GError **error) {
    const char *cache = g_get_user_cache_dir(), *state = g_get_user_state_dir();
    g_autofree char *cache_dir = g_build_filename(cache, "fuji", NULL);
    g_autofree char *state_dir = g_build_filename(state, "fuji", NULL);
    g_autofree char *lock = g_build_filename(cache_dir, "theme.lock", NULL);
    g_autofd int fd = -1;
    if (g_mkdir_with_parents(cache_dir, 0700) < 0 ||
        g_mkdir_with_parents(state_dir, 0700) < 0 ||
        (fd = g_open(lock, O_CREAT | O_RDWR | O_CLOEXEC, 0600)) < 0 || flock(fd, LOCK_EX) < 0) {
        g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(errno), "Cannot lock theme: %s", g_strerror(errno));
        return FALSE;
    }
    g_autoptr(GPtrArray) catalog = fuji_catalog(error);
    if (!catalog) return FALSE;
    const FujiTheme *t = id ? lookup(catalog, id) : fuji_selected(catalog);
    if (!t) {
        g_set_error(error, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT, "Unknown theme: %s", id);
        return FALSE;
    }
    g_autofree char *saved = read_state("highlight");
    const char *highlight = style ? style : (!g_strcmp0(saved, "inlay") ? "inlay" : "solid");
    if (strcmp(highlight, "solid") && strcmp(highlight, "inlay")) {
        g_set_error(error, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT, "Unknown highlight: %s", highlight);
        return FALSE;
    }
    g_autofree char *snapshot = g_strdup_printf("%s %s %s %06x %06x %06x %06x %s %u %s",
        t->id, highlight, t->accent, t->ink, t->sky, t->horizon, t->light, t->scene, t->crop, t->title);
    if (apply && (!publish(state, "selection", t->id, error) || !publish(state, "highlight", highlight, error)))
        return FALSE;
    if (!publish(cache, "active.theme", snapshot, error)) return FALSE;
    if (!apply) return TRUE;
    g_autofree char *command = g_strdup_printf(
        "function() require('modules/window-rules').apply_theme('%s', '%s') end", t->accent, highlight);
    if (!hyprctl("dispatch", command, NULL, error)) return FALSE;
    if (!id && style) return TRUE;
    g_autofree char *path = g_strdup_printf("%s/fuji/views/%s.jpg", g_get_user_config_dir(), t->id);
    g_autofree char *wallpaper = g_strdup_printf(",%s,cover", path);
    if (!hyprctl("hyprpaper", "wallpaper", wallpaper, error)) return FALSE;
    if (notify) {
        g_autoptr(GSubprocess) child = g_subprocess_new(0, NULL, "notify-send", "-a", "Themes", "-i", path,
            "-u", "low", "-h", "string:x-canonical-private-synchronous:fuji-theme", t->title, NULL);
    }
    return TRUE;
}

gboolean fuji_theme_init(GError **error) {
    return update(NULL, NULL, FALSE, FALSE, error);
}

gboolean fuji_apply_theme(const char *id, const char *highlight, gboolean notify, GError **error) {
    return update(id, highlight, TRUE, notify, error);
}
