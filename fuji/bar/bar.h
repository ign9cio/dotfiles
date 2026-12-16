#pragma once

#include <gtk/gtk.h>

typedef enum { BLUETOOTH, NETWORK, OUTPUT, INPUT, BATTERY, DATE, CLOCK, MODULES } Module;

typedef struct {
    GdkMonitor *monitor;
    GtkWidget *window, *mountain, *workspaces, *tray, *coffee, *bell;
    GtkWidget *buttons[MODULES], *icons[MODULES], *levels[MODULES];
} Bar;

extern GList *bars;
void bar_class(GtkWidget *widget, const char *name, gboolean enabled);
void workspaces_start(void);
void workspaces_refresh(void);
void tray_start(void);
void tray_attach(GtkWidget *box);
void status_start(void);
void modes_attach(Bar *bar, GtkWidget *box);
void status_attach(Bar *bar, GtkWidget *box);
void bar_weather(const char *sky);
void bar_panel(const char *name);
void bar_launch(const char *command, const char *option);
