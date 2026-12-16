#pragma once

#include <gtk/gtk.h>
#include <NetworkManager.h>

#define RESOURCE "/fuji/installer/"
#define BACKEND "/usr/local/lib/fuji/install-system"

typedef struct {
    GtkWidget *button, *label, *popover, *search, *list;
    GtkListBoxRow *selected;
} Picker;

void picker_init(Picker *picker, GtkWidget *box, const char *title);
void picker_add(Picker *picker, const char *id, const char *name);
void picker_select(Picker *picker, const char *id);
void picker_clear(Picker *picker);
const char *picker_value(Picker *picker);

typedef struct {
    Picker language, keyboard, zone;
    GtkWidget *test;
    struct xkb_state *keys;
} Region;

void region_init(Region *region, GtkWidget *box);
void region_clear(Region *region);

GtkWidget *label(GtkWidget *box, const char *text, const char *style);
void style(GtkWidget *widget, const char *name);

enum Step { REGION, NETWORK, STORAGE, ACCOUNT, REVIEW, STEPS };
typedef struct {
    GtkWidget *options, *tabs[3], *note, *parts, *map, *undo;
    GtkWidget *fs, *swap, *amount, *space, *home, *encrypt, *secrets, *secret, *repeat;
    GtkWidget *review, *erase, *blocked;
    char *spec, *summary;
    gboolean destructive;
    int mode;
    int total_gib, free_gib;
} Storage;

typedef struct {
    GtkWidget *window, *art, *pane, *stack, *scroll, *title, *description;
    GtkWidget *layout, *exit_prompt, *stay, *exit_button, *prior_focus;
    GtkWidget *steps[STEPS], *numbers[STEPS], *pages[STEPS], *focus[STEPS];
    GtkWidget *back, *next, *action, *terminal, *message, *clock, *status, *signal;
    GtkWidget *network, *storage, *rescan, *hostname, *user, *password, *repeat;
    GtkWidget *summary[5], *confirm, *progress, *phase;
    GdkPixbuf *wallpaper;
    cairo_surface_t *art_cache;
    NMClient *nm;
    Region region;
    Picker disk;
    Storage plan;
    enum Step step;
    gboolean live, busy, done, installed, scanning;
    guint clock_timer;
    GSubprocess *job;
} Installer;

extern const char *titles[STEPS];
void build_window(Installer *app);
void build_pages(Installer *app);
void update_step(Installer *app, enum Step step);
void storage_init(Installer *app);
void scan(Installer *app);
void storage_validate(Installer *app);
void storage_review(Installer *app);
