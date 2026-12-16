#include "font.h"

const char *const fuji_fonts[] = {
    FUJI_DEFAULT_FONT, "Source Sans 3", "IBM Plex Sans", "Noto Sans",
    "Atkinson Hyperlegible", "Roboto", "Lato", "Open Sans", NULL
};

char *fuji_font_path(void) {
    return g_build_filename(g_get_user_state_dir(), "fuji", "font", NULL);
}

/* Persist the name, not its position in the picker. Only catalog names enter
 * CSS, Pango descriptions, toolkit settings and the lock configuration. */
FujiFont fuji_read_font(void) {
    g_autofree char *path = fuji_font_path();
    g_autofree char *text = NULL;
    if (g_file_get_contents(path, &text, NULL, NULL)) {
        g_auto(GStrv) parts = g_strsplit(g_strchomp(text), " ", 2);
        guint64 scale;
        if (parts[0] && parts[1] && g_ascii_string_to_unsigned(parts[0], 10,
                FUJI_FONT_MIN, FUJI_FONT_MAX, &scale, NULL) && !(scale % FUJI_FONT_STEP)) {
            for (int i = 0; fuji_fonts[i]; i++)
                if (g_str_equal(parts[1], fuji_fonts[i])) return (FujiFont){fuji_fonts[i], scale};
        }
    }
    return (FujiFont){fuji_fonts[0], 100};
}

static gboolean apply(FujiFont font, GError **error) {
    g_autofree char *helper = g_build_filename(g_get_user_data_dir(), "fuji", "scripts", "interface-font", NULL);
    g_autofree char *size = g_strdup_printf("%d", font.scale);
    gboolean reset = font.scale == 100 && g_str_equal(font.family, FUJI_DEFAULT_FONT);
    g_autoptr(GSubprocess) proc = g_subprocess_new(0, error, helper, font.family, size,
                                                   reset ? "default" : "custom", NULL);
    return proc && g_subprocess_wait_check(proc, NULL, error);
}

gboolean fuji_restore_font(GError **error) {
    g_autofree char *path = fuji_font_path();
    return !g_file_test(path, G_FILE_TEST_EXISTS) || apply(fuji_read_font(), error);
}

gboolean fuji_save_font(FujiFont font, GError **error) {
    g_return_val_if_fail(g_strv_contains(fuji_fonts, font.family), FALSE);
    g_return_val_if_fail(font.scale >= FUJI_FONT_MIN && font.scale <= FUJI_FONT_MAX &&
                         !(font.scale % FUJI_FONT_STEP), FALSE);
    g_autofree char *path = fuji_font_path();
    g_autofree char *text = g_strdup_printf("%d %s\n", font.scale, font.family);
    if (apply(font, error) && g_file_set_contents_full(path, text, -1,
            G_FILE_SET_CONTENTS_CONSISTENT, 0600, error)) return TRUE;
    apply(fuji_read_font(), NULL);
    return FALSE;
}
