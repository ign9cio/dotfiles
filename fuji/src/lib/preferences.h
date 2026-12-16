#pragma once
#include <gio/gio.h>

int preference(const char *key, int fallback);
gboolean save_preference(const char *key, int value, GError **error);
void watch_preferences(GObject *owner, void (*changed)(void));
char *mode_path(const char *name);
gboolean mode_enabled(const char *name);
void save_mode(const char *name, gboolean enabled);
