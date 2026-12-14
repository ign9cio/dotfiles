#pragma once

#include <gtk/gtk.h>

typedef enum { CODEX, OUTPUT, INPUT, BLUETOOTH, NETWORK, BATTERY, DATE, CLOCK, PROFILE, MODULES } Module;

typedef struct {
    GdkMonitor *monitor;
    GtkWidget *window, *mountain, *workspaces, *tray;
    GtkWidget *buttons[MODULES], *icons[MODULES], *levels[MODULES];
} Bar;

extern GList *bars;
void bar_class(GtkWidget *widget, const char *name, gboolean enabled);
void workspaces_start(void);
void workspaces_refresh(void);
void tray_start(void);
void tray_attach(GtkWidget *box);
void status_start(void);
void status_attach(Bar *bar, GtkWidget *box);
void bar_weather(const char *sky);
void bar_launch(const char *command, const char *option);
