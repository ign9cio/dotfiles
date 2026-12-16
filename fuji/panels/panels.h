#pragma once
#include <gtk/gtk.h>

GtkWidget *monitor_build(GtkApplication *app);
GtkWidget *calendar_build(GtkApplication *app);
GtkWidget *media_build(GtkApplication *app);
GtkWidget *session_build(GtkApplication *app);
int region_select(GApplicationCommandLine *cmd);
void region_cancel(void);
