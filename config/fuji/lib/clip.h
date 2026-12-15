#pragma once

#include <gtk/gtk.h>

typedef struct {
    GBytes *bytes;
    char *mime, *summary, *search;
    const char *type, *icon;
    gint64 time;
    gboolean pinned;
} Clip;

void clip_watch(void (*received)(const char *, GBytes *));
Clip *clip_new(const char *mime, GBytes *bytes);
void clip_free(Clip *clip);
GtkWidget *clip_preview(Clip *clip, gboolean expanded, const char *accent);
