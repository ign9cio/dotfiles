#pragma once
#include <gio/gio.h>

int preference(const char *key, int fallback);
gboolean save_preference(const char *key, int value, GError **error);
void watch_preferences(GObject *owner, void (*changed)(void));
