#include "theme.h"

static int updates;

static void check_theme(const FujiTheme *theme) {
    g_assert_cmpstr(theme->font.family, ==, updates == 2 ? "Source Sans 3" : FUJI_DEFAULT_FONT);
    g_assert_cmpint(theme->font.scale, ==, (updates == 2 ? 110 : 100));
    if (updates++ == 0) {
        g_assert_cmpstr(theme->id, ==, "cedar-mist");
        g_assert_cmpstr(theme->title, ==, "Cedar mist");
        g_assert_cmpuint(theme->crop, ==, 175);
    } else {
        g_assert_cmpstr(theme->id, ==, "offshore");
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
    g_assert_true(g_spawn_command_line_sync("fuji select offshore",
                                           NULL, NULL, &status, NULL));
    g_assert_true(g_spawn_check_wait_status(status, NULL));
    g_timeout_add_seconds(3, timeout, NULL);
    while (updates == 1) g_main_context_iteration(NULL, TRUE);
    g_assert_true(fuji_save_font((FujiFont){"Source Sans 3", 110}, NULL));
    while (updates == 2) g_main_context_iteration(NULL, TRUE);
    g_autofree char *path = fuji_font_path();
    g_assert_true(g_file_set_contents(path, "110 Unknown\n", -1, NULL));
    while (updates == 3) g_main_context_iteration(NULL, TRUE);
    g_assert_true(g_file_set_contents(path, "111 Lato\n", -1, NULL));
    g_assert_cmpstr(fuji_read_font().family, ==, FUJI_DEFAULT_FONT);
    return 0;
}
