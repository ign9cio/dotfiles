#include "actions.h"

gboolean fuji_reload(gboolean build, GError **error) {
    const char *message;
    gboolean ok = FALSE;
    g_autofree char *reply = NULL;
    if (build && !command((const char *[]){"/proc/self/exe", "build", NULL}, NULL, error))
        message = "Fuji build failed. Run fuji build for details.";
    else if (!command((const char *[]){"hyprctl", "reload", NULL}, &reply, error) ||
             !command((const char *[]){"/proc/self/exe", "session", "restart", NULL}, NULL, error))
        message = "Fuji restart failed. Run fuji session status for details.";
    else {
        ok = TRUE;
        message = build ? "Fuji Shell rebuilt and restarted" : "Fuji Shell restarted";
    }
    g_autofree char *icon = g_build_filename(g_get_user_data_dir(), "fuji/resources/alerts/summit.svg", NULL);
    command((const char *[]){"notify-send", "-a", "System", "-i", icon, "-u",
                             ok ? "low" : "normal", message, NULL}, NULL, NULL);
    return ok;
}
