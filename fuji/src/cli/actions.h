#pragma once
#include <gio/gio.h>

gboolean fuji_level(const char *kind, const char *action, GError **error);
gboolean fuji_screenshot(const char *mode, GError **error);
gboolean fuji_reload(gboolean build, GError **error);

/* Only for short-lived CLI actions, never the shell's event loop. */
static inline gboolean command(const char *const *argv, char **output, GError **error) {
    g_autoptr(GSubprocess) child = g_subprocess_newv(argv, output ? G_SUBPROCESS_FLAGS_STDOUT_PIPE : 0, error);
    if (!child) return FALSE;
    if (output && !g_subprocess_communicate_utf8(child, NULL, NULL, output, NULL, error)) return FALSE;
    return g_subprocess_wait_check(child, NULL, error);
}
