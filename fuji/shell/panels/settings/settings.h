#pragma once
#include "control.h"

typedef enum {
    OVERVIEW, NETWORK_PAGE, BLUETOOTH_PAGE, AUDIO_PAGE, POWER_PAGE,
    APPEARANCE, SHELL, SHORTCUTS, PAGE_COUNT
} SettingsPage;

typedef struct {
    GtkWidget *wifi, *network, *radio, *devices, *battery, *estimate, *profiles;
    GtkWidget *slider[2], *level[2], *mute[2];
} Overview;

extern Overview overview_controls;
extern GtkWidget *window;
GdkPixbuf *fuji_thumbnail(const char *id);
void settings_artwork(const char *id, GtkWidget *sidebar, GtkWidget *strip);
void settings_build(GtkApplication *app);
gboolean settings_open(const char *page);
void page_status(SettingsPage page, const char *message);
void network_page(GtkWidget *panel);
void bluetooth_page(GtkWidget *panel);
void audio_page(GtkWidget *panel);
void power_page(GtkWidget *panel);
int network_toggle(void);
int bluetooth_toggle(void);
