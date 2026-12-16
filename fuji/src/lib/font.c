#include "font.h"
#include <glib/gstdio.h>
#include <stdlib.h>
#include <unistd.h>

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

static gboolean fontconfig(FujiFont font, GError **error) {
    g_autofree char *target = g_build_filename(g_get_user_config_dir(), "fontconfig/conf.d/60-fuji.conf", NULL);
    g_autofree char *link = g_file_read_link(target, NULL);
    if (!link) return TRUE;
    g_autofree char *shell = g_build_filename(g_get_user_data_dir(), "fuji", NULL);
    g_autofree char *root = realpath(shell, NULL);
    if (!root) return TRUE;
    g_autofree char *original = g_canonicalize_filename("../config/fontconfig/60-fuji.conf", root);
    g_autofree char *state = g_build_filename(g_get_user_state_dir(), "fuji/toolkits", NULL);
    g_autofree char *generated = g_build_filename(state, "fontconfig-60-fuji.conf", NULL);
    if (strcmp(link, original) && strcmp(link, generated)) return TRUE;
    gboolean reset = font.scale == 100 && g_str_equal(font.family, FUJI_DEFAULT_FONT);
    const char *source = reset ? original : generated;
    if (!reset) {
        g_autofree char *body = NULL;
        if (!g_file_get_contents(original, &body, NULL, error)) return FALSE;
        g_autoptr(GString) xml = g_string_new(body);
        g_autofree char *family = g_strdup_printf("<family>%s</family>", font.family);
        g_string_replace(xml, "<family>Inter</family>", family, 1);
        if (g_mkdir_with_parents(state, 0700)) goto failed;
        if (!g_file_set_contents_full(generated, xml->str, -1, G_FILE_SET_CONTENTS_CONSISTENT, 0600, error))
            return FALSE;
    }
    if (strcmp(link, source)) {
        g_autofree char *temp = g_strdup_printf("%s.%d", target, getpid());
        if (symlink(source, temp)) goto failed;
        if (g_rename(temp, target)) {
            int saved = errno;
            g_unlink(temp);
            errno = saved;
            goto failed;
        }
    }
    return TRUE;
failed:
    g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(errno), "Fontconfig: %s", g_strerror(errno));
    return FALSE;
}

static gboolean apply(FujiFont font, GError **error) {
    if (!fontconfig(font, error)) return FALSE;
    GSettingsSchemaSource *schemas = g_settings_schema_source_get_default();
    g_autoptr(GSettingsSchema) schema = schemas ?
        g_settings_schema_source_lookup(schemas, "org.gnome.desktop.interface", TRUE) : NULL;
    if (!schema) return TRUE;
    g_autoptr(GSettings) settings = g_settings_new_full(schema, NULL, NULL);
    g_autofree char *name = g_strdup_printf("%s %d", font.family, fuji_pixels(font, 11));
    if (!g_settings_set_string(settings, "font-name", name)) {
        g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_FAILED, "Cannot set interface font");
        return FALSE;
    }
    g_settings_sync();
    return TRUE;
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
