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

/* Deliver the initial theme synchronously, then follow changes until owner dies. */
void fuji_watch_theme(GObject *owner, FujiThemeChanged changed);
