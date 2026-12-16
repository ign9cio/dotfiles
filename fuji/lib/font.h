#pragma once
#include <gio/gio.h>

/* Also used when building the installer, which never reads desktop state. */
#define FUJI_DEFAULT_FONT "Inter"
enum { FUJI_FONT_MIN = 90, FUJI_FONT_MAX = 120, FUJI_FONT_STEP = 10 };
typedef struct {
    const char *family;
    int scale;
} FujiFont;

extern const char *const fuji_fonts[];
char *fuji_font_path(void);
FujiFont fuji_read_font(void);
gboolean fuji_restore_font(GError **error);
gboolean fuji_save_font(FujiFont font, GError **error);

static inline int fuji_pixels(FujiFont font, int px) {
    return (px * font.scale + 50) / 100;
}
