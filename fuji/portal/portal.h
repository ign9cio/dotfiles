#pragma once
#include "ui.h"

typedef struct Request Request;
struct Request {
    GDBusMethodInvocation *call;
    GVariant *args, *options;
    const char *app, *method, *path;
    guint registration;
    GtkWidget *window, *list, *entry, *choices, *chooser, *confirm, *panel;
    GtkWidget *browse, *preview;
    char *destination;
    GCancellable *printing;
    gboolean (*accept)(Request *, GVariantBuilder *);
};

const char *option(Request *r, const char *key, const char *fallback);
gboolean flag(Request *r, const char *key, gboolean fallback);
void add_choices(Request *r, GtkWidget *box);
void file_dialog(Request *r, const char *title);
void prompt_dialog(Request *r);
void update_apps(Request *r, GVariant *apps);
gboolean print_dialog(Request *r, const char *title);
GtkWidget *dialog_panel(Request *r, const char *title, const char *no, const char *yes, gboolean safe);
GtkWidget *app_identity(Request *r, GtkWidget *box, int size);
void clear_print_jobs(void);
void finish_request(Request *r, guint response, GVariant *results);
