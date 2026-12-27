#pragma once
#include "control.h"

typedef enum {
    OVERVIEW, NETWORK_PAGE, BLUETOOTH_PAGE, AUDIO_PAGE, POWER_PAGE,
    APPEARANCE, SHELL, SHORTCUTS, PAGE_COUNT
} SettingsPage;

enum { SECTION_GAP = 20, GROUP_GAP = 10 };

typedef struct {
    GtkWidget *theme_title, *wifi, *network, *radio, *devices, *battery, *estimate, *profiles;
    GtkWidget *slider[2], *level[2], *mute[2];
} Overview;

extern Overview overview_controls;
extern GtkWidget *window;
extern GtkWidget *shell_preview;
GtkWidget *settings_column(GtkWidget *parent, int spacing);
GtkWidget *settings_group(GtkWidget *parent, const char *title);
GtkWidget *settings_link_to(GtkWidget *parent, SettingsPage page, const char *title);
void settings_style(GtkWidget *widget, const char *name);
GdkPixbuf *fuji_thumbnail(const char *id);
GdkPixbuf *fuji_landscape(const char *id);
GtkWidget *settings_banner(int width, int height);
void settings_artwork(const char *id, GtkWidget *sidebar, GtkWidget *strip);
void settings_build(GtkApplication *app);
gboolean settings_open(const char *page);
void page_status(SettingsPage page, const char *message);
void overview_page(GtkWidget *panel);
void shell_page(GtkWidget *panel);
void shortcuts_page(GtkWidget *panel);
void appearance_page(GtkWidget *panel);
void appearance_theme(const FujiTheme *theme);
void appearance_focus(void);
void appearance_hint(gboolean picking);
gboolean appearance_key(guint key);
GtkWidget *desktop_preview(void);
void preview_desktop(const FujiTheme *theme, FujiFont font);
void network_page(GtkWidget *panel);
void bluetooth_page(GtkWidget *panel);
void audio_page(GtkWidget *panel);
void power_page(GtkWidget *panel);
int network_toggle(void);
int bluetooth_toggle(void);
