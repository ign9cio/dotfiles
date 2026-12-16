#include "actions.h"
#include <math.h>

gboolean fuji_level(const char *kind, const char *action, GError **error) {
    gboolean up = g_str_equal(action, "up"), down = g_str_equal(action, "down");
    gboolean show = g_str_equal(action, "show");
    g_autofree char *status = NULL, *number = NULL, *text = NULL;
    int percent;
    if (g_str_equal(kind, "brightness")) {
        if (!up && !down && !show) return FALSE;
        const char *args[] = {"brightnessctl", "-c", "backlight", "-m", show ? "info" : "set",
                              show ? NULL : up ? "10%+" : "10%-", NULL};
        if (!command(args, &status, error)) return FALSE;
        g_auto(GStrv) fields = g_strsplit(status, ",", 5);
        gint64 value;
        if (g_strv_length(fields) < 4 || !g_str_has_suffix(fields[3], "%")) goto invalid;
        fields[3][strlen(fields[3]) - 1] = '\0';
        if (!g_ascii_string_to_signed(fields[3], 10, 0, 100, &value, error)) return FALSE;
        percent = value;
    } else {
        const char *device;
        if (g_str_equal(kind, "volume")) device = "@DEFAULT_AUDIO_SINK@";
        else if (g_str_equal(kind, "mic")) device = "@DEFAULT_AUDIO_SOURCE@";
        else return FALSE;
        const char *raise[] = {"wpctl", "set-volume", "-l", "1", device, "5%+", NULL};
        const char *lower[] = {"wpctl", "set-volume", device, "5%-", NULL};
        const char *mute[] = {"wpctl", "set-mute", device, "toggle", NULL};
        if (!show) {
            if (!up && !down && !g_str_equal(action, "mute")) return FALSE;
            if (!command(up ? raise : down ? lower : mute, NULL, error)) return FALSE;
        }
        if (!command((const char *[]){"wpctl", "get-volume", device, NULL}, &status, error)) return FALSE;
        char *start = strchr(status, ':'), *end;
        if (!start) goto invalid;
        start++;
        double value = g_ascii_strtod(start, &end);
        if (end == start || !isfinite(value) || value < 0 || value > G_MAXINT / 100) goto invalid;
        percent = strstr(status, "[MUTED]") ? -1 : lround(value * 100);
    }
    number = g_strdup_printf("%d", percent);
    if (command((const char *[]){"/proc/self/exe", "osd", kind, number, action, NULL}, NULL, NULL)) return TRUE;
    text = percent < 0 ? g_strdup("Muted") : g_strconcat(number, "%", NULL);
    return command((const char *[]){"notify-send", "-u", "low", "-h",
        "string:x-canonical-private-synchronous:level", kind, text, NULL}, NULL, error);
invalid:
    g_set_error(error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA, "Invalid %s reading", kind);
    return FALSE;
}
