/* Short-lived command dispatcher. No GTK initialization on the shortcut path. */
#include "theme.h"
#include "preferences.h"
#include "cli/actions.h"
#include <errno.h>
#include <fcntl.h>
#include <glib/gstdio.h>
#include <json-glib/json-glib.h>
#include <sys/file.h>
#include <unistd.h>

static const char *usage =
    "fuji current | select THEME | refresh\n"
    "     launcher | clipboard | center | dnd | lock | monitor | screenshot [region|full|window]\n"
    "     settings [PAGE] | audio | network [toggle] | bluetooth [toggle] | power | calendar | media\n"
    "     level DEVICE ACTION | osd DEVICE LEVEL ACTION | weather | miniature\n"
    "     session [menu|start|status|restart [SERVICE]] | build | reload [--build]\n";

static gboolean execute(const char *const *args, GError **error) {
    execvp(args[0], (char *const *)args);
    g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(errno), "%s: %s", args[0], g_strerror(errno));
    return FALSE;
}

static gboolean client(const char *name, char **args, GError **error) {
    g_autofree char *self = g_file_read_link("/proc/self/exe", error);
    if (!self) return FALSE;
    g_autofree char *dir = g_path_get_dirname(self);
    g_autofree char *path = g_build_filename(dir, name, NULL);
    args[0] = path;
    return execute((const char *const *)args, error);
}

static gboolean action(const char *app, const char *name, GVariant *argument, GError **error) {
    g_autofree char *bus_name = g_strconcat("local.fuji.", app, NULL);
    g_autofree char *path = g_strconcat("/local/fuji/", app, NULL);
    GVariantBuilder parameters;
    g_variant_builder_init(&parameters, G_VARIANT_TYPE("av"));
    if (argument) g_variant_builder_add(&parameters, "v", argument);
    g_autoptr(GVariant) body = g_variant_ref_sink(g_variant_new("(sava{sv})", name, &parameters, NULL));
    g_autoptr(GDBusConnection) bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, error);
    if (!bus) return FALSE;
    g_autoptr(GVariant) reply = g_dbus_connection_call_sync(bus, bus_name, path, "org.gtk.Actions",
        "Activate", body, G_VARIANT_TYPE_UNIT, G_DBUS_CALL_FLAGS_NONE, 2000, NULL, error);
    return reply != NULL;
}

static gboolean session(int count, char **args, GError **error) {
    static const char *shell[] = {
        "fuji-modes.service", "fuji-bar.service", "fuji-launcher.service",
        "fuji-notifications.service", "fuji-osd.service", "fuji-battery.service", "fuji-clipboard.service",
        "fuji-auth.service", "fuji-idle.service", "fuji-panels.service", NULL
    };
    static const char *extras[] = {
        "fuji-build.service", "hyprpaper.service", "xdg-desktop-portal-fuji.service", NULL
    };
    if (!count || (count == 1 && g_str_equal(args[0], "status"))) {
        const char *cmd[6 + G_N_ELEMENTS(shell) + G_N_ELEMENTS(extras)] = {"systemctl", "--user", "--no-pager",
            "list-units", "--all", "fuji-session.target"};
        memcpy(cmd + 6, shell, sizeof(shell));
        memcpy(cmd + 6 + G_N_ELEMENTS(shell) - 1, extras, sizeof(extras));
        return execute(cmd, error);
    }
    if (count == 1 && g_str_equal(args[0], "start")) {
        g_autoptr(GSubprocess) env = g_subprocess_new(0, error, "dbus-update-activation-environment",
            "--systemd", "FUJI_SESSION", "WAYLAND_DISPLAY", "HYPRLAND_INSTANCE_SIGNATURE", "XDG_CURRENT_DESKTOP",
            "XDG_SESSION_TYPE", "GTK_USE_PORTAL", "GDK_DEBUG", "QT_QPA_PLATFORMTHEME", NULL);
        if (!env || !g_subprocess_wait_check(env, NULL, error)) return FALSE;
        return execute((const char *[]){"systemctl", "--user", "start", "fuji-session.target", NULL}, error);
    }
    if (count == 1 && g_str_equal(args[0], "restart")) {
        /* One transaction stops both mode users before systemd clears their state. */
        const char *cmd[3 + G_N_ELEMENTS(shell)] = {"systemctl", "--user", "restart"};
        memcpy(cmd + 3, shell, sizeof(shell));
        return execute(cmd, error);
    }
    if (count == 2 && g_str_equal(args[0], "restart")) {
        g_autofree char *unit = g_str_has_suffix(args[1], ".service") ? g_strdup(args[1]) :
                                g_strconcat(args[1], ".service", NULL);
        if (g_strv_contains(shell, unit) || g_strv_contains(extras, unit))
            return execute((const char *[]){"systemctl", "--user", "restart", unit, NULL}, error);
    }
    if (count == 1 && g_str_equal(args[0], "menu"))
        return action("Panels", "open", g_variant_new_string("session"), error);
    return FALSE;
}

static gboolean configure_lock(GError **error);

static gboolean lock_screen(GError **error) {
    g_autofree char *dir = g_build_filename(g_get_user_cache_dir(), "fuji", NULL);
    g_autofree char *lock = g_build_filename(dir, "lock-screen.lock", NULL);
    if (g_mkdir_with_parents(dir, 0700) < 0) goto failed;
    /* Deliberately keep the exclusive lock across exec until unlock. */
    int fd = g_open(lock, O_CREAT | O_RDWR, 0600);
    if (fd < 0) goto failed;
    if (flock(fd, LOCK_EX | LOCK_NB) < 0) {
        if (errno == EWOULDBLOCK) return TRUE;
        goto failed;
    }
    if (access("/etc/pam.d/hyprlock", R_OK)) goto failed;
    return configure_lock(error);
failed:
    g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(errno), "Screen not locked: %s", g_strerror(errno));
    return FALSE;
}

/* Hyprlock positions percentages per output, but its fonts and offsets use
 * physical pixels. Fit the shared row to the smallest connected viewport.
 * Never depend on a responsive compositor to generate the lock config. */
static double lock_scale(void) {
    g_autofree char *json = NULL;
    if (!command((const char *[]){"timeout", "-k", "0.1", "0.25", "hyprctl", "-j", "monitors", NULL}, &json, NULL))
        return 1;
    g_autoptr(JsonParser) parser = json_parser_new();
    if (!json_parser_load_from_data(parser, json, -1, NULL)) return 1;
    JsonNode *root = json_parser_get_root(parser);
    if (!JSON_NODE_HOLDS_ARRAY(root)) return 1;
    JsonArray *outputs = json_node_get_array(root);
    double scale = 0;
    for (guint i = 0; i < json_array_get_length(outputs); i++) {
        JsonObject *output = json_array_get_object_element(outputs, i);
        int w = json_object_get_int_member_with_default(output, "width", 0);
        int h = json_object_get_int_member_with_default(output, "height", 0);
        if (w <= 0 || h <= 0) continue;
        gboolean rotated = json_object_get_int_member_with_default(output, "transform", 0) & 1;
        double fit = MIN((rotated ? h : w) / 1280., (rotated ? w : h) / 720.);
        if (!scale || fit < scale) scale = fit;
    }
    return scale ? CLAMP(scale, 0.5, 3.0) : 1;
}

static gboolean configure_lock(GError **error) {
    g_autoptr(GPtrArray) catalog = fuji_catalog(error);
    if (!catalog) return FALSE;
    const FujiTheme *theme = fuji_selected(catalog);
    g_autofree char *art = g_build_filename(g_get_user_data_dir(), "fuji", NULL);
    g_autofree char *source = g_build_filename(art, "hypr", "hyprlock.conf", NULL);
    g_autofree char *target = g_build_filename(g_get_user_cache_dir(), "fuji", "hyprlock.conf", NULL);
    g_autofree char *body = NULL;
    if (!g_file_get_contents(source, &body, NULL, error)) return FALSE;
    FujiFont font = fuji_read_font();
    g_autofree char *wallpaper = fuji_wallpaper(theme->id);
    gboolean ampm = preference("clock-format", 24) == 12;
    double scale = lock_scale();
    g_autoptr(GString) config = g_string_new(NULL);
    g_string_append_printf(config, "$wallpaper = %s\n$accent_hex = %s\n"
        "$emblem = %s/resources/logos/engawa.png\n$font = %s, Symbols Nerd Font\n"
        "$clock_format = %s\n", wallpaper, theme->accent, art, font.family,
        ampm ? "%I:%M<span size=\"x-small\"> %p</span>" : "%H:%M");
    /* Engawa geometry at 1280 × 720. Only text follows the user font scale. */
    int clock_size = fuji_pixels(font, ampm ? 33 : 48);
    const struct { const char *name; int value; } sizes[] = {
        {"clock_size", clock_size}, {"date_size", fuji_pixels(font, 15)},
        {"info_size", fuji_pixels(font, 11)}, {"shade", 236}, {"rule", 158},
        {"clock_y", 96 - clock_size * 7 / 8}, {"weekday_y", 96}, {"date_y", 72}, {"status_y", 86},
        {"field_height", 48}, {"sun_size", 25}, {"sun_x", 10}, {"sun_y", 34},
        {"peak_size", 32}, {"peak_y", 39}
    };
    for (guint i = 0; i < G_N_ELEMENTS(sizes); i++)
        g_string_append_printf(config, "$%s = %d\n", sizes[i].name, (int)(sizes[i].value * scale + .5));
    g_string_append(config, body);
    if (!g_file_set_contents(target, config->str, config->len, error)) return FALSE;
    return execute((const char *[]){"hyprlock", "--config", target, "--grace", "0", NULL}, error);
}

/* Only the weather command performs network I/O. Keep it out of the bar's
 * event loop and reuse the cache across bar restarts. */
static const char *summit(void) {
    g_autoptr(GSubprocess) proc = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE, NULL,
        "curl", "-fsS", "--max-time", "6",
        "https://api.open-meteo.com/v1/forecast?latitude=35.36&longitude=138.73&current=weather_code", NULL);
    g_autofree char *data = NULL;
    if (!proc || !g_subprocess_communicate_utf8(proc, NULL, NULL, &data, NULL, NULL) ||
        !g_subprocess_get_successful(proc)) return "clear";
    g_autoptr(JsonParser) parser = json_parser_new();
    if (!json_parser_load_from_data(parser, data, -1, NULL)) return "clear";
    g_autoptr(JsonNode) codes = json_path_query("$.current.weather_code", json_parser_get_root(parser), NULL);
    if (!codes || !json_array_get_length(json_node_get_array(codes))) return "clear";
    int code = json_array_get_int_element(json_node_get_array(codes), 0);
    if (code == 45 || code == 48) return "mist";
    if ((code >= 71 && code <= 77) || code == 85 || code == 86) return "snow";
    if ((code >= 50 && code <= 69) || (code >= 80 && code <= 82) || code >= 90) return "rain";
    return "clear";
}

static gboolean weather(gboolean miniature, GError **error) {
    g_autofree char *dir = g_build_filename(g_get_user_cache_dir(), "fuji", NULL);
    g_autofree char *file = g_build_filename(dir, "weather", NULL);
    GStatBuf st;
    gboolean stale = g_stat(file, &st) || g_get_real_time() / G_USEC_PER_SEC - st.st_mtime >= 1700;
    if (miniature) {
        g_autoptr(GPtrArray) catalog = fuji_catalog(error);
        if (!catalog) return FALSE;
        g_autofree char *sky = NULL;
        g_file_get_contents(file, &sky, NULL, NULL);
        g_print("{\"text\":\" \",\"class\":[\"theme-%s\",\"%s\"]}\n",
                fuji_selected(catalog)->id, sky ? g_strstrip(sky) : "clear");
        if (stale) {
            g_autofree char *self = g_file_read_link("/proc/self/exe", NULL);
            g_autoptr(GSubprocess) child = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE, NULL, self, "weather", NULL);
        }
        return TRUE;
    }
    if (!stale) return TRUE;
    g_autofree char *lock = g_strconcat(file, ".lock", NULL);
    g_mkdir_with_parents(dir, 0700);
    g_autofd int fd = g_open(lock, O_CREAT | O_RDWR | O_CLOEXEC, 0600);
    if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB) < 0) {
        if (errno == EWOULDBLOCK) return TRUE;
        g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(errno), "Weather cache: %s", g_strerror(errno));
        return FALSE;
    }
    return g_file_set_contents(file, summit(), -1, error);
}

static gboolean idle(GError **error) {
    g_autofree char *source = g_build_filename(g_get_user_data_dir(), "fuji", "hypr", "hypridle.conf", NULL);
    g_autofree char *target = g_build_filename(g_get_user_runtime_dir(), "fuji-idle.conf", NULL);
    int minutes = preference("idle", 5);
    g_autofree char *text = NULL;
    if (minutes >= 1 && minutes <= 60 && minutes != 5 && g_file_get_contents(source, &text, NULL, NULL)) {
        g_autoptr(GString) config = g_string_new(text);
        g_autofree char *timeout = g_strdup_printf("timeout = %d", minutes * 60);
        if (g_string_replace(config, "timeout = 300", timeout, 1) &&
            g_file_set_contents_full(target, config->str, -1, G_FILE_SET_CONTENTS_CONSISTENT, 0600, NULL))
            return execute((const char *[]){"hypridle", "--config", target, NULL}, error);
    }
    return execute((const char *[]){"hypridle", "--config", source, NULL}, error);
}

static gboolean run(int argc, char **argv, GError **error) {
    if (argc < 2) return FALSE;
    const char *cmd = argv[1];
    int n = argc - 2;
    char **args = argv + 2;
    if (g_str_equal(cmd, "--help") || g_str_equal(cmd, "help")) { g_print("%s", usage); return TRUE; }
    if (g_str_equal(cmd, "session")) return session(n, args, error);
    if (g_str_equal(cmd, "init") && !n) return fuji_theme_init(error) && fuji_restore_font(error);
    if (g_str_equal(cmd, "wallpaper") && !n) {
        g_autofree char *path = g_build_filename(g_get_user_data_dir(), "fuji/hypr/hyprpaper.conf", NULL);
        return execute((const char *[]){"hyprpaper", "--config", path, NULL}, error);
    }
    if (g_str_equal(cmd, "idle") && !n) return idle(error);
    if (g_str_equal(cmd, "build") && !n) {
        g_autofree char *art = g_build_filename(g_get_user_data_dir(), "fuji", NULL);
        g_autofree char *makefile = g_build_filename(art, "Makefile", NULL);
        if (!g_file_test(makefile, G_FILE_TEST_IS_REGULAR)) {
            g_set_error_literal(error, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED,
                                "Run ./install from your checkout before building the shell.");
            return FALSE;
        }
        return execute((const char *[]){"make", "-s", "-C", art, "build", NULL}, error);
    }
    if (g_str_equal(cmd, "current") && !n) {
        g_autoptr(GPtrArray) catalog = fuji_catalog(error);
        if (!catalog) return FALSE;
        const FujiTheme *theme = fuji_selected(catalog);
        g_print("%s %s\n", theme->id, theme->accent);
        return TRUE;
    }
    if (g_str_equal(cmd, "select") && n == 1)
        return fuji_apply_theme(args[0], FALSE, error);
    if (g_str_equal(cmd, "refresh") && !n) {
        /* Hyprpaper's Type=simple unit can start us before IPC is ready. */
        for (int i = 0; i < 30; i++) {
            g_autoptr(GSubprocess) ready = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE |
                G_SUBPROCESS_FLAGS_STDERR_SILENCE, error, "hyprctl", "hyprpaper", "listactive", NULL);
            if (!ready) return FALSE;
            if (g_subprocess_wait_check(ready, NULL, NULL)) break;
            g_usleep(100000);
        }
        return fuji_apply_theme(NULL, FALSE, error);
    }
    if (g_str_equal(cmd, "lock") && !n) return lock_screen(error);
    if ((g_str_equal(cmd, "weather") || g_str_equal(cmd, "miniature")) && !n)
        return weather(g_str_equal(cmd, "miniature"), error);
    if ((g_str_equal(cmd, "center") || g_str_equal(cmd, "dnd")) && !n)
        return action("Notifications", cmd, NULL, error);
    if (g_str_equal(cmd, "fullscreen") && n == 1 && (!strcmp(args[0], "true") || !strcmp(args[0], "false")))
        return action("Notifications", cmd, g_variant_new_boolean(g_str_equal(args[0], "true")), error);
    if (g_str_equal(cmd, "screenshot") && n <= 1)
        return fuji_screenshot(n ? args[0] : "region", error);
    if (g_str_equal(cmd, "level") && (n == 1 || n == 2))
        return fuji_level(args[0], n == 2 ? args[1] : "show", error);
    if (g_str_equal(cmd, "reload") && (!n || (n == 1 && g_str_equal(args[0], "--build"))))
        return fuji_reload(n == 1, error);
    if (g_str_equal(cmd, "drun")) cmd = "launcher";
    if (g_str_equal(cmd, "wifi")) cmd = "network";
    if (g_str_equal(cmd, "portal")) cmd = "xdg-desktop-portal-fuji";
    if (g_str_equal(cmd, "launcher") || g_str_equal(cmd, "clipboard") || g_str_equal(cmd, "osd")) {
        if (n == 1 && g_str_equal(args[0], "--serve")) return client(cmd, argv + 1, error);
        if (g_str_equal(cmd, "osd")) {
            gint64 level;
            if (n != 3 || !g_ascii_string_to_signed(args[1], 10, -1, G_MAXINT, &level, error)) return FALSE;
            if (action("Osd", "show", g_variant_new("(sis)", args[0], (int)level, args[2]), NULL)) return TRUE;
        } else {
            if (n) return FALSE;
            if (action(g_str_equal(cmd, "launcher") ? "Launcher" : "Clipboard", "toggle", NULL, NULL)) return TRUE;
        }
        return client(cmd, argv + 1, error);
    }
    if (g_str_equal(cmd, "panels") && n == 1 && g_str_equal(args[0], "--serve"))
        return client("panels", argv + 2, error);
    if (n == 1 && g_str_equal(args[0], "toggle") &&
        (g_str_equal(cmd, "network") || g_str_equal(cmd, "bluetooth")))
        return client("panels", argv, error);
    static const char *pages[] = {"overview", "audio", "power", "network", "bluetooth",
                                  "appearance", "shell", "shortcuts", NULL};
    static const char *panels[] = {"audio", "power", "network", "bluetooth", "monitor", "calendar", "media", NULL};
    if (g_str_equal(cmd, "settings") && (!n || (n == 1 && g_strv_contains(pages, args[0]))))
        return action("Panels", "open", g_variant_new_string(n ? args[0] : "overview"), error);
    if (!n && g_strv_contains(panels, cmd))
        return action("Panels", "open", g_variant_new_string(cmd), error);
    static const char *clients[] = {"bar", "auth", "notifications", "xdg-desktop-portal-fuji", NULL};
    if (!n && g_strv_contains(clients, cmd)) return client(cmd, argv + 1, error);
    return FALSE;
}

int main(int argc, char **argv) {
    if (argc == 2 && g_str_equal(argv[1], "region")) {
        /* Forward stdout and the exit code to the screenshot command. */
        g_autoptr(GApplication) app = g_application_new("local.fuji.Panels",
            G_APPLICATION_IS_LAUNCHER | G_APPLICATION_HANDLES_COMMAND_LINE);
        return g_application_run(app, argc, argv);
    }
    g_autoptr(GError) error = NULL;
    if (run(argc, argv, &error)) return 0;
    if (!error) g_printerr("%s", usage);
    else {
        g_printerr("fuji: %s\n", error->message);
        if (!g_strcmp0(argv[1], "lock")) {
            g_autoptr(GSubprocess) notice = g_subprocess_new(0, NULL, "notify-send", "-u", "critical",
                                                           "Screen not locked", error->message, NULL);
        }
    }
    return 1;
}
