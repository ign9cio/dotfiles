/* One session notification owner. Expired toasts remain readable in history,
 * but no longer expose actions or send a second NotificationClosed signal. */
#include "ui.h"
#include "preferences.h"
#include <gtk-layer-shell.h>
#include <gio/gdesktopappinfo.h>

#define BUS "org.freedesktop.Notifications"
#define PATH "/org/freedesktop/Notifications"
#define HISTORY 60
#define VISIBLE 5
#define TOAST_WIDTH 370

typedef struct {
    guint id, timer;
    int timeout, progress;
    guint8 urgency;
    gboolean live, transient, resident, suppressed, feedback;
    char *app, *title, *body, *tag, *time;
    const char *glyph;
    GStrv actions;
    GdkPixbuf *image;
    GtkWidget *toast, *row;
} Note;

static GQueue history = G_QUEUE_INIT;
static guint next_id, owner;
static gboolean failed;
static GDBusConnection *bus;
static GtkWidget *center, *items, *empty, *count;
static gboolean dnd, fullscreen;
static char *dnd_file;

static void render(void);

static Note *lookup(guint id) {
    for (GList *it = history.head; it; it = it->next) {
        Note *n = it->data;
        if (n->id == id) return n;
    }
    return NULL;
}

static void remove_widget(GtkWidget **widget) {
    if (*widget) gtk_widget_destroy(*widget);
    *widget = NULL;
}

static void free_note(Note *n) {
    if (n->timer) g_source_remove(n->timer);
    remove_widget(&n->toast);
    remove_widget(&n->row);
    g_clear_object(&n->image);
    g_free(n->app);
    g_free(n->title);
    g_free(n->body);
    g_free(n->tag);
    g_free(n->time);
    g_strfreev(n->actions);
    g_free(n);
}

static void close_note(Note *n, guint reason, gboolean erase) {
    if (n->live) {
        g_dbus_connection_emit_signal(bus, NULL, PATH, BUS, "NotificationClosed",
                                      g_variant_new("(uu)", n->id, reason), NULL);
        n->live = FALSE;
    }
    if (erase || n->transient) {
        g_queue_remove(&history, n);
        free_note(n);
    } else {
        if (n->timer) g_source_remove(n->timer);
        n->timer = 0;
        remove_widget(&n->toast);
        remove_widget(&n->row);
    }
}

static gboolean expire(gpointer data) {
    Note *n = data;
    n->timer = 0;
    close_note(n, 1, FALSE);
    render();
    return G_SOURCE_REMOVE;
}

static void action(Note *n, const char *key) {
    if (!n->live) return;
    g_dbus_connection_emit_signal(bus, NULL, PATH, BUS, "ActionInvoked",
                                  g_variant_new("(us)", n->id, key), NULL);
    if (!n->resident) close_note(n, 2, TRUE);
    render();
}

static void button_clicked(GtkButton *button, gpointer data) {
    Note *n = data;
    const char *key = g_object_get_data(G_OBJECT(button), "action");
    if (key) action(n, key);
    else {
        close_note(n, 2, TRUE);
        render();
    }
}

static gboolean click(GtkWidget *widget G_GNUC_UNUSED, GdkEventButton *event, gpointer data) {
    Note *n = data;
    if (event->button == 3) {
        for (GList *it = history.head, *next; it; it = next) {
            next = it->next;
            Note *other = it->data;
            if (other->live) close_note(other, 2, FALSE);
        }
    } else if (event->button == 2 && n->live && n->actions[0]) {
        action(n, n->actions[0]);
        return TRUE;
    } else if (event->button == 1) {
        if (n->live) {
            for (int i = 0; n->actions[i] && n->actions[i+1]; i += 2) {
                if (g_str_equal(n->actions[i], "default")) {
                    action(n, "default");
                    return TRUE;
                }
            }
        }
        close_note(n, 2, FALSE);
    } else return FALSE;
    render();
    return TRUE;
}

static GtkWidget *text(GtkWidget *box, const char *value, const char *style, int lines) {
    GtkWidget *label = fuji_label(box, value, style);
    /* Let the card, not the longest line, determine the surface width. */
    gtk_label_set_max_width_chars(GTK_LABEL(label), 1);
    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
    gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
    gtk_label_set_line_wrap_mode(GTK_LABEL(label), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_lines(GTK_LABEL(label), lines);
    gtk_widget_set_hexpand(label, TRUE);
    return label;
}

static GtkWidget *card(Note *n, gboolean toast) {
    GtkWidget *event = gtk_event_box_new();
    gtk_event_box_set_visible_window(GTK_EVENT_BOX(event), FALSE);
    gtk_widget_add_events(event, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK);
    g_signal_connect(event, "button-release-event", G_CALLBACK(click), n);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_container_add(GTK_CONTAINER(event), box);
    GtkStyleContext *style = gtk_widget_get_style_context(box);
    gtk_style_context_add_class(style, "card");
    if (n->urgency == 2) gtk_style_context_add_class(style, "critical");
    if (n->image) {
        g_autoptr(GdkPixbuf) small = NULL;
        if (!toast) {
            int w = gdk_pixbuf_get_width(n->image), h = gdk_pixbuf_get_height(n->image);
            double scale = 26. / MAX(w, h);
            small = gdk_pixbuf_scale_simple(n->image, MAX(1, w*scale), MAX(1, h*scale), GDK_INTERP_BILINEAR);
        }
        GtkWidget *image = gtk_image_new_from_pixbuf(small ? small : n->image);
        gtk_widget_set_valign(image, GTK_ALIGN_START);
        gtk_container_add(GTK_CONTAINER(box), image);
    } else {
        GtkWidget *glyph = fuji_label(box, n->glyph, "glyph");
        gtk_widget_set_valign(glyph, GTK_ALIGN_START);
        gtk_label_set_xalign(GTK_LABEL(glyph), .5);
    }
    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_VERTICAL, toast ? 5 : 4);
    gtk_box_pack_start(GTK_BOX(box), content, TRUE, TRUE, 0);
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_add(GTK_CONTAINER(content), header);
    text(header, n->app, "source", 1);
    fuji_label(header, n->time, "muted");
    GtkWidget *close = gtk_button_new_with_label("×");
    gtk_style_context_add_class(gtk_widget_get_style_context(close), "close");
    gtk_widget_set_tooltip_text(close, "Dismiss");
    g_signal_connect(close, "clicked", G_CALLBACK(button_clicked), n);
    gtk_container_add(GTK_CONTAINER(header), close);
    text(content, n->title, "summary", toast ? 2 : 3);
    if (*n->body) text(content, n->body, "body", toast ? 3 : 12);
    if (n->progress >= 0) {
        GtkWidget *bar = gtk_progress_bar_new();
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), MIN(n->progress, 100) / 100.);
        gtk_container_add(GTK_CONTAINER(content), bar);
    }
    if (n->live) {
        GtkWidget *actions = NULL;
        for (int i = 0; n->actions[i] && n->actions[i+1]; i += 2) {
            if (g_str_equal(n->actions[i], "default")) continue;
            if (!actions) {
                actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
                gtk_container_add(GTK_CONTAINER(content), actions);
            }
            GtkWidget *button = gtk_button_new_with_label(n->actions[i+1]);
            gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(button))), PANGO_ELLIPSIZE_END);
            g_object_set_data(G_OBJECT(button), "action", n->actions[i]);
            g_signal_connect(button, "clicked", G_CALLBACK(button_clicked), n);
            gtk_container_add(GTK_CONTAINER(actions), button);
        }
    }
    gtk_widget_show_all(event);
    return event;
}

/* Each toast maps independently so Hyprland can animate arrivals and exits
 * without replaying the animation for the rest of the stack. */
static int place_toast(Note *n, int bottom) {
    if (!n->toast) {
        n->toast = gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_widget_set_name(n->toast, "toasts");
        GtkWindow *win = GTK_WINDOW(n->toast);
        gtk_layer_init_for_window(win);
        gtk_layer_set_namespace(win, "fuji-notifications");
        gtk_layer_set_layer(win, GTK_LAYER_SHELL_LAYER_OVERLAY);
        gtk_layer_set_keyboard_mode(win, GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
        gtk_layer_set_anchor(win, GTK_LAYER_SHELL_EDGE_RIGHT, TRUE);
        gtk_layer_set_anchor(win, GTK_LAYER_SHELL_EDGE_BOTTOM, TRUE);
        gtk_layer_set_margin(win, GTK_LAYER_SHELL_EDGE_RIGHT, 15);
        gtk_window_set_resizable(win, FALSE);
        gtk_widget_set_size_request(n->toast, TOAST_WIDTH, -1);
    }
    if (!gtk_bin_get_child(GTK_BIN(n->toast)))
        gtk_container_add(GTK_CONTAINER(n->toast), card(n, TRUE));
    gtk_layer_set_margin(GTK_WINDOW(n->toast), GTK_LAYER_SHELL_EDGE_BOTTOM, bottom);
    gtk_widget_show(n->toast);
    int height;
    gtk_widget_get_preferred_height_for_width(gtk_bin_get_child(GTK_BIN(n->toast)), TOAST_WIDTH, NULL, &height);
    return bottom + height + 9;
}

static void render(void) {
    gboolean open = gtk_widget_get_visible(center);
    Note *toasts[VISIBLE];
    int visible = 0, index = 0;
    for (GList *it = history.head; it; it = it->next) {
        Note *n = it->data;
        if (open && !n->row) {
            n->row = card(n, FALSE);
            gtk_container_add(GTK_CONTAINER(items), n->row);
            gtk_box_reorder_child(GTK_BOX(items), n->row, index);
        }
        index++;
        if (!n->live) continue;
        if (open || (dnd && !n->feedback && n->urgency < 2)) n->suppressed = TRUE;
        gboolean defer = fullscreen && !n->urgency && !n->suppressed;
        gboolean show = !defer && !n->suppressed && visible < VISIBLE;
        if (show) toasts[visible++] = n;
        else remove_widget(&n->toast);
        if (!n->timer && n->timeout && (show || n->suppressed))
            n->timer = g_timeout_add(n->timeout, expire, n);
    }
    if (open) {
        g_autofree char *total = g_strdup_printf("%u", history.length);
        gtk_label_set_text(GTK_LABEL(count), total);
    }
    gtk_widget_set_visible(empty, !history.length);
    int bottom = 15;
    while (visible) bottom = place_toast(toasts[--visible], bottom);
}

static GdkPixbuf *image_for(const char *icon, GVariant *hints) {
    const GVariantType *type = G_VARIANT_TYPE("(iiibiiay)");
    g_autoptr(GVariant) raw = g_variant_lookup_value(hints, "image-data", type);
    if (!raw) raw = g_variant_lookup_value(hints, "image_data", type);
    if (raw) {
        int width, height, stride, bits, channels;
        gboolean alpha;
        g_autoptr(GVariant) pixels = NULL;
        g_variant_get(raw, "(iiibii@ay)", &width, &height, &stride, &alpha, &bits, &channels, &pixels);
        gsize size;
        const guint8 *data = g_variant_get_fixed_array(pixels, &size, 1);
        if (width > 0 && height > 0 && width <= 8192 && height <= 8192 && bits == 8 &&
            channels == (alpha ? 4 : 3) && stride >= width * channels &&
            (guint64)stride * (height - 1) + width * channels <= size) {
            g_autoptr(GdkPixbuf) pix = gdk_pixbuf_new_from_data(data, GDK_COLORSPACE_RGB, alpha,
                                                               bits, width, height, stride, NULL, NULL);
            double scale = 48. / MAX(width, height);
            return gdk_pixbuf_scale_simple(pix, MAX(1, width * scale), MAX(1, height * scale), GDK_INTERP_BILINEAR);
        }
    }
    const char *path = NULL;
    if (!g_variant_lookup(hints, "image-path", "&s", &path))
        g_variant_lookup(hints, "image_path", "&s", &path);
    const char *sources[] = {path, icon};
    for (guint i = 0; i < G_N_ELEMENTS(sources); i++) {
        const char *name = sources[i];
        if (!name || !*name || strstr(name, "/fuji/alerts/") ||
            g_str_has_prefix(name, "dialog-") || g_str_has_prefix(name, "notification-")) continue;
        g_autofree char *file = g_filename_from_uri(name, NULL, NULL);
        GdkPixbuf *image;
        if (file || g_path_is_absolute(name)) {
            image = gdk_pixbuf_new_from_file_at_scale(file ? file : name, 80, 64, TRUE, NULL);
        } else {
            g_autoptr(GIcon) themed = g_themed_icon_new(name);
            image = fuji_icon(themed, 32);
        }
        if (image) return image;
    }
    const char *desktop;
    if (g_variant_lookup(hints, "desktop-entry", "&s", &desktop) && !strchr(desktop, '/')) {
        g_autofree char *id = g_strconcat(desktop, g_str_has_suffix(desktop, ".desktop") ? "" : ".desktop", NULL);
        g_autoptr(GDesktopAppInfo) app = g_desktop_app_info_new(id);
        if (app) return fuji_icon(g_app_info_get_icon(G_APP_INFO(app)), 32);
    }
    return NULL;
}

static const char *fallback(const Note *n) {
    if (g_str_equal(n->app, "Power")) return "󱊡";
    if (g_str_equal(n->app, "Screenshot")) return "󰹑";
    if (g_str_equal(n->app, "Themes")) return "󰸉";
    if (g_str_equal(n->app, "System")) {
        if (g_str_has_prefix(n->title, "Wi-Fi")) return "󰖩";
        if (g_str_has_prefix(n->title, "Bluetooth")) return "󰂯";
        return "󰒓";
    }
    return n->urgency == 2 ? "󰀪" : "󰂜";
}

static guint publish(Note *n, guint replace);

static guint notify(GVariant *parameters) {
    const char *app, *icon, *title, *body, *tag = NULL;
    guint replace;
    g_autoptr(GVariant) hints = NULL;
    Note *n = g_new0(Note, 1);
    g_variant_get(parameters, "(&su&s&s&s^as@a{sv}i)", &app, &replace, &icon, &title,
                  &body, &n->actions, &hints, &n->timeout);
    if (!g_variant_lookup(hints, "x-dunst-stack-tag", "&s", &tag))
        g_variant_lookup(hints, "x-canonical-private-synchronous", "&s", &tag);
    n->app = g_strdup(*app ? app : "Notification");
    n->tag = g_strdup(tag);
    n->title = g_utf8_substring(title, 0, MIN(g_utf8_strlen(title, -1), 512));
    n->body = g_utf8_substring(body, 0, MIN(g_utf8_strlen(body, -1), 8192));
    n->image = image_for(icon, hints);
    n->urgency = 1;
    n->progress = -1;
    g_variant_lookup(hints, "urgency", "y", &n->urgency);
    n->glyph = fallback(n);
    g_variant_lookup(hints, "value", "i", &n->progress);
    g_variant_lookup(hints, "transient", "b", &n->transient);
    g_variant_lookup(hints, "resident", "b", &n->resident);
    if (n->timeout < 0) n->timeout = n->urgency ? CLAMP(preference("duration", 5), 1, 60)*1000 : 2000;
    return publish(n, replace);
}

static guint publish(Note *n, guint replace) {
    g_autoptr(GDateTime) now = g_date_time_new_now_local();
    n->time = g_date_time_format(now, "%H:%M");
    n->live = TRUE;
    Note *old = lookup(replace);
    if (old && !old->live) old = NULL;
    if (!old && n->tag && *n->tag) {
        for (GList *it = history.head; it; it = it->next) {
            Note *candidate = it->data;
            if (candidate->feedback == n->feedback && g_strcmp0(candidate->tag, n->tag) == 0 &&
                g_str_equal(candidate->app, n->app)) {
                old = candidate;
                break;
            }
        }
    }
    n->id = old && old->live ? old->id : ++next_id;
    if (old) {
        /* A replacement (e.g. progress) updates the existing surface in place. */
        if (old->toast) {
            n->toast = g_steal_pointer(&old->toast);
            gtk_widget_destroy(gtk_bin_get_child(GTK_BIN(n->toast)));
        }
        g_queue_remove(&history, old);
        free_note(old);
    }
    g_queue_push_head(&history, n);
    if (history.length > HISTORY) close_note(g_queue_peek_tail(&history), 4, TRUE);
    render();
    return n->id;
}

static void call(GDBusConnection *connection G_GNUC_UNUSED, const char *sender G_GNUC_UNUSED,
                 const char *path G_GNUC_UNUSED, const char *interface G_GNUC_UNUSED,
                 const char *method, GVariant *parameters, GDBusMethodInvocation *invocation,
                 gpointer data G_GNUC_UNUSED) {
    GVariant *reply = NULL;
    if (g_str_equal(method, "Notify")) {
        reply = g_variant_new("(u)", notify(parameters));
    } else if (g_str_equal(method, "CloseNotification")) {
        guint id;
        g_variant_get(parameters, "(u)", &id);
        Note *n = lookup(id);
        if (n && n->live) close_note(n, 3, TRUE);
        render();
    } else if (g_str_equal(method, "GetServerInformation")) {
        reply = g_variant_new("(ssss)", "Fuji", "Fuji", "1.0", "1.2");
    } else if (g_str_equal(method, "GetCapabilities")) {
        const char *caps[] = {"body", "actions", "icon-static", NULL};
        reply = g_variant_new("(^as)", caps);
    }
    g_dbus_method_invocation_return_value(invocation, reply);
}

static void clear(GtkButton *button G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    while (history.length) close_note(g_queue_peek_head(&history), 2, TRUE);
    render();
}

/* User feedback stays visible in DND without marking it as a critical alert. */
static void mode_feedback(const char *mode, gboolean enabled, const char *glyph) {
    Note *n = g_new0(Note, 1);
    n->feedback = TRUE;
    n->app = g_strdup("System");
    n->tag = g_strdup(mode);
    n->title = g_strdup_printf("%s %s", mode, enabled ? "on" : "off");
    n->body = g_strdup("");
    n->actions = g_new0(char *, 1);
    n->glyph = glyph;
    n->progress = -1;
    n->urgency = 1;
    n->timeout = 2000;
    publish(n, 0);
}

static void awake_feedback(GSimpleAction *action G_GNUC_UNUSED, GVariant *state, gpointer data G_GNUC_UNUSED) {
    mode_feedback("Stay Awake", g_variant_get_boolean(state), "󰅶");
}

static void set_quiet(GSimpleAction *action, GVariant *state, gpointer data G_GNUC_UNUSED) {
    if (dnd == g_variant_get_boolean(state)) return;
    dnd = g_variant_get_boolean(state);
    g_simple_action_set_state(action, state);
    g_file_set_contents(dnd_file, dnd ? "on" : "off", -1, NULL);
    mode_feedback("Do Not Disturb", dnd, dnd ? "󰂛" : "󰂚");
}

static void quiet_action(GSimpleAction *action, GVariant *args G_GNUC_UNUSED,
                          gpointer data G_GNUC_UNUSED) {
    g_action_change_state(G_ACTION(action), g_variant_new_boolean(!dnd));
}

static void toggle_center(GSimpleAction *action G_GNUC_UNUSED, GVariant *args G_GNUC_UNUSED,
                          gpointer data G_GNUC_UNUSED) {
    if (gtk_widget_get_visible(center)) gtk_widget_hide(center);
    else gtk_window_present(GTK_WINDOW(center));
    render();
}

static void set_fullscreen(GSimpleAction *action G_GNUC_UNUSED, GVariant *args, gpointer data G_GNUC_UNUSED) {
    fullscreen = g_variant_get_boolean(args);
    render();
}

static void restyle(const FujiTheme *theme) {
    fuji_style(center, theme);
}

static void build_ui(GtkApplication *app) {
    center = fuji_window(app, "Fuji notifications", "notifications/notifications.css");
    gtk_window_set_default_size(GTK_WINDOW(center), 370, 432);
    gtk_window_set_resizable(GTK_WINDOW(center), FALSE);
    g_signal_connect(center, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    GtkWidget *panel = fuji_panel(center, 0);
    gtk_widget_set_name(panel, "center");
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_container_add(GTK_CONTAINER(panel), header);
    fuji_label(header, "󰂚", "glyph");
    gtk_widget_set_name(header, "heading");
    gtk_widget_set_valign(header, GTK_ALIGN_START);
    GtkWidget *title = fuji_label(header, "Notifications", NULL);
    gtk_widget_set_name(title, "title");
    count = fuji_label(header, "", "source");
    gtk_widget_set_hexpand(count, TRUE);
    GtkWidget *close = gtk_button_new_with_label("×");
    g_signal_connect_swapped(close, "clicked", G_CALLBACK(gtk_widget_hide), center);
    gtk_container_add(GTK_CONTAINER(header), close);
    GtkWidget *footer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_name(footer, "footer");
    gtk_box_pack_end(GTK_BOX(panel), footer, FALSE, FALSE, 0);
    fuji_label(footer, "Do not disturb", NULL);
    GtkWidget *quiet = gtk_switch_new();
    gtk_widget_set_valign(quiet, GTK_ALIGN_CENTER);
    atk_object_set_name(gtk_widget_get_accessible(quiet), "Do not disturb");
    g_autofree char *dir = g_build_filename(g_get_user_state_dir(), "fuji", NULL);
    g_mkdir_with_parents(dir, 0700);
    dnd_file = g_build_filename(dir, "dnd", NULL);
    g_autofree char *saved = NULL;
    dnd = g_file_get_contents(dnd_file, &saved, NULL, NULL) && g_str_equal(saved, "on");
    GSimpleAction *dnd_action = G_SIMPLE_ACTION(g_action_map_lookup_action(G_ACTION_MAP(app), "dnd"));
    g_simple_action_set_state(dnd_action, g_variant_new_boolean(dnd));
    gtk_actionable_set_action_name(GTK_ACTIONABLE(quiet), "app.dnd");
    gtk_container_add(GTK_CONTAINER(footer), quiet);
    GtkWidget *clear_all = gtk_button_new_with_label("Clear all");
    g_signal_connect(clear_all, "clicked", G_CALLBACK(clear), NULL);
    gtk_box_pack_end(GTK_BOX(footer), clear_all, FALSE, FALSE, 0);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_EXTERNAL, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(scroll, -1, 328);
    gtk_box_pack_start(GTK_BOX(panel), scroll, TRUE, TRUE, 0);
    items = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_name(items, "history");
    gtk_container_add(GTK_CONTAINER(scroll), items);
    empty = fuji_label(items, "No notifications", "empty");
    gtk_label_set_xalign(GTK_LABEL(empty), .5);
    gtk_widget_show_all(panel);
    fuji_watch_theme(G_OBJECT(center), restyle);
}

static void name_lost(GDBusConnection *connection G_GNUC_UNUSED, const char *name, gpointer data) {
    failed = TRUE;
    g_warning("Cannot own %s; another notification server may be running", name);
    g_application_quit(data);
}

static void startup(GtkApplication *app, gpointer data G_GNUC_UNUSED) {
    watch_preferences(G_OBJECT(app), NULL);
    build_ui(app);
    bus = g_application_get_dbus_connection(G_APPLICATION(app));
    g_autofree char *path = g_build_filename(g_get_user_config_dir(), "fuji", "notifications", "notifications.xml", NULL);
    g_autofree char *xml = NULL;
    if (!g_file_get_contents(path, &xml, NULL, NULL)) g_error("Cannot read %s", path);
    g_autoptr(GDBusNodeInfo) node = g_dbus_node_info_new_for_xml(xml, NULL);
    static const GDBusInterfaceVTable vtable = {.method_call = call};
    if (!node || !g_dbus_connection_register_object(bus, PATH, node->interfaces[0], &vtable, NULL, NULL, NULL))
        g_error("Cannot register notification interface");
    owner = g_bus_own_name_on_connection(bus, BUS, G_BUS_NAME_OWNER_FLAGS_DO_NOT_QUEUE,
                                          NULL, name_lost, app, NULL);
}

int main(int argc, char **argv) {
    g_set_prgname("fuji-notifications");
    g_autoptr(GtkApplication) app = gtk_application_new("local.fuji.Notifications", G_APPLICATION_IS_SERVICE);
    const GActionEntry actions[] = {
        {.name = "center", .activate = toggle_center},
        {.name = "awake-feedback", .activate = awake_feedback, .parameter_type = "b"},
        {.name = "dnd", .activate = quiet_action, .state = "false", .change_state = set_quiet},
        {.name = "fullscreen", .activate = set_fullscreen, .parameter_type = "b"},
    };
    g_action_map_add_action_entries(G_ACTION_MAP(app), actions, G_N_ELEMENTS(actions), NULL);
    g_signal_connect(app, "startup", G_CALLBACK(startup), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    if (owner) g_bus_unown_name(owner);
    g_free(dnd_file);
    return failed ? 1 : status;
}
