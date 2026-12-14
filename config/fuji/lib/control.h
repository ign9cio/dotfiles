#pragma once
#include "ui.h"
#include "events.h"

extern GtkWidget *window;
int control(const char *name, const char *title, void (*build)(GtkWidget *panel));
GtkWidget *row(GtkWidget *box);
GtkWidget *panel_header(GtkWidget *panel, const char *name, int width);
void panel_footer(GtkWidget *panel, const char *hint);
GtkWidget *empty_state(const char *icon, const char *message, int size, GtkWidget **label);
GtkWidget *device_list(GtkWidget *panel);
GtkWidget *caption(GtkWidget *box, const char *text);
GtkWidget *button(GtkWidget *box, const char *label, GCallback clicked, gpointer data);
void status(const char *message);
void empty_box(GtkWidget *box);
void completed(GObject *object, GAsyncResult *result, gpointer data);
int toggle_radio(GDBusProxy *proxy, const char *property, FujiEvent on, FujiEvent off);
