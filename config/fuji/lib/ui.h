#pragma once

#include <gtk/gtk.h>
#include "theme.h"

/* Override the user's Mountain widget rules inside Fuji clients. */
#define FUJI_STYLE_PRIORITY (GTK_STYLE_PROVIDER_PRIORITY_USER + 1)

GtkWidget *fuji_window(GtkApplication *app, const char *title, const char *stylesheet);
GtkWidget *fuji_panel(GtkWidget *window, int spacing);
GtkWidget *fuji_label(GtkWidget *box, const char *text, const char *style);
const char *fuji_glyph(const char *name, const char *fallback);
void fuji_style(GtkWidget *window, const FujiTheme *theme);
