#pragma once

#include <gio/gio.h>

/* Strings are borrowed for the duration of the callback. */
typedef struct {
    const char *id, *highlight, *accent, *scene;
    unsigned ink, sky, horizon, light;
    unsigned crop;
    const char *title;
} FujiTheme;

typedef void (*FujiThemeChanged)(const FujiTheme *theme);

/* The catalog owns each entry and its strings. */
GPtrArray *fuji_catalog(GError **error);
const FujiTheme *fuji_selected(GPtrArray *catalog);
gboolean fuji_theme_init(GError **error);
gboolean fuji_apply_theme(const char *id, const char *highlight, gboolean notify, GError **error);

/* Deliver the initial theme synchronously, then follow changes until owner dies. */
void fuji_watch_theme(GObject *owner, FujiThemeChanged changed);
