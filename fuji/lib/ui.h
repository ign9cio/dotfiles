#pragma once

#include <gtk/gtk.h>
#include "theme.h"

/* Override the user's Mountain widget rules inside Fuji clients. */
#define FUJI_STYLE_PRIORITY (GTK_STYLE_PROVIDER_PRIORITY_USER + 1)

GtkWidget *fuji_window(GtkApplication *app, const char *title, const char *stylesheet);
void fuji_keyboard_focus(GtkWidget *window);
GtkWidget *fuji_panel(GtkWidget *window, int spacing);
GtkWidget *fuji_label(GtkWidget *box, const char *text, const char *style);
GdkPixbuf *fuji_icon(GIcon *icon, int size);
void fuji_append_style(GtkWidget *window, const char *stylesheet);
void fuji_style(GtkWidget *window, const FujiTheme *theme);
void fuji_load_css(GtkCssProvider *css, const FujiTheme *theme, const char *sheet);
PangoFontDescription *fuji_face(FujiFont font, int pixels, PangoWeight weight);
