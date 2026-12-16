#pragma once

#include "font.h"

/* Strings are borrowed for the duration of the callback. */
typedef struct {
    const char *id, *accent, *scene;
    unsigned ink, sky, horizon, light;
    unsigned crop;
    const char *title;
    FujiFont font;
} FujiTheme;

typedef void (*FujiThemeChanged)(const FujiTheme *theme);

/* The catalog owns each entry and its strings. */
GPtrArray *fuji_catalog(GError **error);
char *fuji_wallpaper(const char *id);
const FujiTheme *fuji_selected(GPtrArray *catalog);
gboolean fuji_theme_init(GError **error);
gboolean fuji_apply_theme(const char *id, gboolean notify, GError **error);

/* Deliver the initial theme synchronously, then follow changes until owner dies. */
void fuji_watch_theme(GObject *owner, FujiThemeChanged changed);
