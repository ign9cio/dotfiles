#include "theme.h"

static int updates;

static void check_theme(const FujiTheme *theme) {
    if (updates++ == 0) {
        g_assert_cmpstr(theme->id, ==, "cedar-mist");
        g_assert_cmpstr(theme->title, ==, "Cedar mist");
        g_assert_cmpuint(theme->crop, ==, 175);
        g_assert_cmpstr(theme->highlight, ==, "solid");
    } else {
        g_assert_cmpstr(theme->id, ==, "offshore");
        g_assert_cmpstr(theme->highlight, ==, "inlay");
        g_assert_cmpstr(theme->scene, ==, "ocean,rain");
        g_assert_cmphex(theme->ink, ==, 0x101625);
    }
}

static gboolean timeout(gpointer data G_GNUC_UNUSED) {
    g_error("No live theme change received");
}

int main(void) {
    g_autoptr(GObject) owner = g_object_new(G_TYPE_OBJECT, NULL);
    fuji_watch_theme(owner, check_theme);
    g_assert_cmpint(updates, ==, 1);
    int status;
    g_assert_true(g_spawn_command_line_sync("../scripts/fuji select offshore inlay",
                                           NULL, NULL, &status, NULL));
    g_assert_true(g_spawn_check_wait_status(status, NULL));
    g_timeout_add_seconds(3, timeout, NULL);
    while (updates == 1) g_main_context_iteration(NULL, TRUE);
    return 0;
}
