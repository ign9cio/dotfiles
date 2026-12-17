#include "bar.h"
#include "preferences.h"
#include <NetworkManager.h>
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>
#include <upower.h>
#include <math.h>

typedef struct {
    char *text, *tip, *state, *level;
} Status;

static Status values[MODULES];
static GDBusObjectManager *bluez;
static NMClient *network;
static gboolean has_wifi;
static GPtrArray *batteries;
static const char *modules[] = {"bluetooth", "network", "volume", "microphone", "battery", "date", "clock"};
static void apply(Bar *bar, Module module, const char *old) {
    Status *value = &values[module];
    GtkWidget *button = bar->buttons[module];
    if (old) bar_class(button, old, FALSE);
    if (value->state) bar_class(button, value->state, TRUE);
    if (value->text) gtk_label_set_markup(GTK_LABEL(bar->icons[module]), value->text);
    if (value->level) gtk_label_set_text(GTK_LABEL(bar->levels[module]), value->level);
    gtk_widget_set_tooltip_text(button, value->tip);
    gtk_widget_set_visible(button, value->text && preference(modules[module], 1));
}

static void publish(Module module, const char *text, const char *tip, const char *state, const char *level) {
    Status *value = &values[module];
    if (!g_strcmp0(text, value->text) && !g_strcmp0(tip, value->tip) &&
        !g_strcmp0(state, value->state) && !g_strcmp0(level, value->level)) return;
    g_autofree char *old = value->state;
    g_free(value->text);
    g_free(value->tip);
    g_free(value->level);
    *value = (Status){g_strdup(text), g_strdup(tip), g_strdup(state), g_strdup(level)};
    for (GList *it = bars; it; it = it->next) apply(it->data, module, old);
}

#define SAVER "org.freedesktop.ScreenSaver"
static GDBusConnection *idle_bus;
static char *idle_owner;
static guint idle_cookie;
static gboolean awake, pending, restoring;
static void toggle_coffee(void);
static GSimpleAction *stay;
static GDBusConnection *login_bus;
static GUnixFDList *lid_lock;
static guint lid_generation;

static gboolean draw_coffee(GtkWidget *button, cairo_t *cr, gpointer unused G_GNUC_UNUSED) {
    GtkStyleContext *style = gtk_widget_get_style_context(button);
    GdkRGBA color;
    gtk_style_context_get_color(style, gtk_style_context_get_state(style), &color);
    gdk_cairo_set_source_rgba(cr, &color);
    cairo_translate(cr, gtk_widget_get_allocated_width(button) / 2.,
                    gtk_widget_get_allocated_height(button) / 2.);
    cairo_scale(cr, .75, .75);
    cairo_set_line_width(cr, 2);
    cairo_move_to(cr, 6, 0);
    cairo_curve_to(cr, 14, -2, 12, 6, 6, 5);
    cairo_stroke(cr);
    cairo_move_to(cr, -8, -2);
    cairo_line_to(cr, 6, -2);
    cairo_line_to(cr, 6, 3);
    cairo_curve_to(cr, 6, 10, -8, 10, -8, 3);
    cairo_fill(cr);
    if (awake) {
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_width(cr, 1.6);
        for (int x = -5; x <= 3; x += 4) {
            cairo_move_to(cr, x, -5);
            cairo_curve_to(cr, x + 2, -7, x - 2, -8, x, x == -1 ? -12 : -10);
        }
        cairo_stroke(cr);
    }
    return FALSE;
}

static void coffee_state(GtkWidget *button) {
    bar_class(button, "awake", awake);
    gtk_widget_set_tooltip_text(button, !awake ? "Stay Awake: off" : lid_lock ?
        "Stay Awake: idle locking and lid suspend paused" :
        "Stay Awake: idle locking paused, lid suspend not inhibited");
    atk_object_set_name(gtk_widget_get_accessible(button), awake ? "Stay awake: on" : "Stay awake: off");
    gtk_widget_set_sensitive(button, idle_owner != NULL);
    gtk_widget_queue_draw(button);
}

static void refresh_coffee(void) {
    g_simple_action_set_enabled(stay, idle_owner && !pending);
    g_simple_action_set_state(stay, g_variant_new_boolean(awake));
    for (GList *it = bars; it; it = it->next) coffee_state(((Bar *)it->data)->coffee);
}

static void lid_reply(GObject *bus, GAsyncResult *result, gpointer data) {
    g_autoptr(GError) error = NULL;
    g_autoptr(GUnixFDList) fds = NULL;
    g_autoptr(GVariant) reply = g_dbus_connection_call_with_unix_fd_list_finish(
        G_DBUS_CONNECTION(bus), &fds, result, &error);
    if (GPOINTER_TO_UINT(data) != lid_generation) return;
    if (reply && fds && g_unix_fd_list_get_length(fds) == 1)
        lid_lock = g_steal_pointer(&fds);
    else
        g_warning("Stay Awake: cannot inhibit lid suspend: %s", error ? error->message : "missing descriptor");
    refresh_coffee();
}

static void update_lid(void) {
    /* logind holds the inhibitor only while the returned descriptor is open.
     * Discard late replies after a toggle or a service restart. */
    lid_generation++;
    g_clear_object(&lid_lock);
    if (!awake || !login_bus) return;
    g_dbus_connection_call_with_unix_fd_list(login_bus, "org.freedesktop.login1",
        "/org/freedesktop/login1", "org.freedesktop.login1.Manager", "Inhibit",
        g_variant_new("(ssss)", "handle-lid-switch", "Fuji Bar", "Stay Awake", "block"),
        G_VARIANT_TYPE("(h)"), G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, NULL, NULL,
        lid_reply, GUINT_TO_POINTER(lid_generation));
}

static void login_ready(GDBusConnection *bus, const char *name G_GNUC_UNUSED,
                        const char *owner G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    g_set_object(&login_bus, bus);
    update_lid();
}

static void login_gone(GDBusConnection *bus G_GNUC_UNUSED, const char *name G_GNUC_UNUSED,
                       gpointer data G_GNUC_UNUSED) {
    g_clear_object(&login_bus);
    update_lid();
    refresh_coffee();
}

static void idle_gone(GDBusConnection *bus G_GNUC_UNUSED, const char *name G_GNUC_UNUSED,
                      gpointer data G_GNUC_UNUSED) {
    g_clear_pointer(&idle_owner, g_free);
    g_clear_object(&idle_bus);
    awake = FALSE;
    update_lid();
    pending = restoring = FALSE;
    refresh_coffee();
}

static void idle_ready(GDBusConnection *bus, const char *name G_GNUC_UNUSED,
                       const char *owner, gpointer data G_GNUC_UNUSED) {
    idle_bus = g_object_ref(bus);
    idle_owner = g_strdup(owner);
    if (mode_enabled("awake")) {
        restoring = TRUE;
        toggle_coffee();
        return;
    }
    refresh_coffee();
}

static void notification_action(const char *name, GVariant *arg) {
    GDBusConnection *bus = g_application_get_dbus_connection(g_application_get_default());
    g_autoptr(GDBusActionGroup) group =
        g_dbus_action_group_get(bus, "local.fuji.Notifications", "/local/fuji/Notifications");
    g_action_group_activate_action(G_ACTION_GROUP(group), name, arg);
}

static void idle_reply(GObject *bus, GAsyncResult *result, gpointer data) {
    g_autofree char *owner = data;
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_connection_call_finish(G_DBUS_CONNECTION(bus), result, &error);
    if (g_strcmp0(owner, idle_owner)) return;
    pending = FALSE;
    gboolean restored = restoring;
    restoring = FALSE;
    if (!reply) {
        if (error) g_warning("Stay awake: %s", error->message);
        refresh_coffee();
        return;
    }
    if (!awake) g_variant_get(reply, "(u)", &idle_cookie);
    awake = !awake;
    update_lid();
    refresh_coffee();
    if (!restored) {
        save_mode("awake", awake);
        notification_action("awake-feedback", g_variant_new_boolean(awake));
    }
}

static void toggle_coffee(void) {
    if (!idle_owner || pending) return;
    pending = TRUE;
    refresh_coffee();
    /* Hypridle ties the cookie to this bus client. Never save it across sessions. */
    g_dbus_connection_call(idle_bus, idle_owner, "/org/freedesktop/ScreenSaver", SAVER,
        awake ? "UnInhibit" : "Inhibit",
        awake ? g_variant_new("(u)", idle_cookie) : g_variant_new("(ss)", "Fuji Bar", "Stay awake"),
        G_VARIANT_TYPE(awake ? "()" : "(u)"), 0, -1, NULL, idle_reply, g_strdup(idle_owner));
}

static void set_awake(GSimpleAction *action G_GNUC_UNUSED, GVariant *value, gpointer data G_GNUC_UNUSED) {
    if (g_variant_get_boolean(value) != awake) toggle_coffee();
}

static gboolean dnd;

static void bell_state(GtkWidget *button) {
    gtk_button_set_label(GTK_BUTTON(button), dnd ? "󰂛" : "󰂚");
    bar_class(button, "quiet", dnd);
    atk_object_set_name(gtk_widget_get_accessible(button), dnd ? "Do not disturb: on" : "Do not disturb: off");
}

static void toggle_dnd(void) {
    notification_action("dnd", NULL);
}

static gboolean bell_press(GtkWidget *button G_GNUC_UNUSED, GdkEventButton *event, gpointer data G_GNUC_UNUSED) {
    if (event->button != GDK_BUTTON_SECONDARY) return FALSE;
    notification_action("center", NULL);
    return TRUE;
}

void modes_attach(Bar *bar, GtkWidget *box) {
    GtkWidget *modes = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_name(modes, "modes");
    gtk_container_add(GTK_CONTAINER(box), modes);
    bar->coffee = gtk_button_new();
    gtk_widget_set_name(bar->coffee, "coffee");
    g_signal_connect_after(bar->coffee, "draw", G_CALLBACK(draw_coffee), NULL);
    g_signal_connect(bar->coffee, "clicked", G_CALLBACK(toggle_coffee), NULL);
    coffee_state(bar->coffee);
    gtk_container_add(GTK_CONTAINER(modes), bar->coffee);
    bar->bell = gtk_button_new();
    gtk_widget_set_name(bar->bell, "bell");
    g_signal_connect(bar->bell, "clicked", G_CALLBACK(toggle_dnd), NULL);
    g_signal_connect(bar->bell, "button-press-event", G_CALLBACK(bell_press), NULL);
    bell_state(bar->bell);
    gtk_container_add(GTK_CONTAINER(modes), bar->bell);
}

static void session_menu(void) {
    bar_panel("session");
}

static void level(Module module, const char *action) {
    g_autofree char *cli = g_build_filename(g_get_home_dir(), ".local/bin/fuji", NULL);
    g_autoptr(GSubprocess) child = g_subprocess_new(0, NULL, cli, "level", module == OUTPUT ? "volume" : "mic", action, NULL);
}

static gboolean press(GtkWidget *widget G_GNUC_UNUSED, GdkEventButton *event, gpointer data) {
    if (event->type != GDK_BUTTON_PRESS) return TRUE;
    Module module = GPOINTER_TO_INT(data);
    gboolean right = event->button == 3;
    if (event->button == 2) {
        if (module == OUTPUT) bar_panel("media");
        if (module == CLOCK) session_menu();
        if (module == DATE) notification_action("center", NULL);
        return TRUE;
    }
    if (!right && event->button != 1) return FALSE;
    switch (module) {
    case OUTPUT: case INPUT:
        if (right) bar_panel("audio");
        else level(module, "mute");
        break;
    case BLUETOOTH: case NETWORK:
        if (right && module == NETWORK && !has_wifi) break;
        if (right) bar_launch(modules[module], "toggle");
        else bar_panel(modules[module]);
        break;
    case BATTERY: bar_panel("power"); break;
    case DATE: case CLOCK: bar_panel("calendar"); break;
    default: break;
    }
    return TRUE;
}

static gboolean scroll(GtkWidget *widget G_GNUC_UNUSED, GdkEventScroll *event, gpointer data) {
    Module module = GPOINTER_TO_INT(data);
    static double total[MODULES];
    if (event->direction == GDK_SCROLL_SMOOTH) {
        if (event->is_stop) { total[module] = 0; return TRUE; }
        total[module] += event->delta_y;
    } else total[module] = event->direction == GDK_SCROLL_UP ? -1 : 1;
    if (fabs(total[module]) >= 1) {
        level(module, total[module] < 0 ? "up" : "down");
        total[module] = 0;
    }
    return TRUE;
}

static gboolean drawer(GtkWidget *button, GdkEventCrossing *event, GtkRevealer *revealer) {
    if (event->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    gboolean open = event->type == GDK_ENTER_NOTIFY && preference("drawers", 1);
    bar_class(button, "expanded", open);
    gtk_revealer_set_reveal_child(revealer, open);
    return FALSE;
}

void status_attach(Bar *bar, GtkWidget *box) {
    const char *names[] = {
        [BLUETOOTH] = "bluetooth", [NETWORK] = "network", [OUTPUT] = "audio", [INPUT] = "audio",
        [BATTERY] = "charge", [DATE] = "clock", [CLOCK] = "clock-tab"
    };
    for (int i = 0; i < MODULES; i++) {
        GtkWidget *b = bar->buttons[i] = gtk_button_new();
        gtk_widget_set_name(b, names[i]);
        if (i == DATE) bar_class(b, "date", TRUE);
        gtk_container_add(GTK_CONTAINER(box), b);
        GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
        gtk_widget_set_halign(line, GTK_ALIGN_CENTER);
        gtk_container_add(GTK_CONTAINER(b), line);
        GtkWidget *icon = bar->icons[i] = gtk_label_new("");
        bar_class(icon, "symbol", TRUE);
        gtk_container_add(GTK_CONTAINER(line), icon);
        gtk_widget_show_all(line);
        gtk_widget_set_no_show_all(b, TRUE);
        g_signal_connect(b, "button-press-event", G_CALLBACK(press), GINT_TO_POINTER(i));
        if (i == OUTPUT || i == INPUT || i == BATTERY) {
            GtkWidget *reveal = gtk_revealer_new();
            gtk_revealer_set_transition_type(GTK_REVEALER(reveal), GTK_REVEALER_TRANSITION_TYPE_SLIDE_LEFT);
            gtk_revealer_set_transition_duration(GTK_REVEALER(reveal), 150);
            gtk_container_add(GTK_CONTAINER(line), reveal);
            GtkWidget *extra = bar->levels[i] = gtk_label_new("");
            gtk_widget_set_margin_start(extra, 5);
            gtk_container_add(GTK_CONTAINER(reveal), extra);
            gtk_widget_show_all(reveal);
            g_signal_connect(b, "enter-notify-event", G_CALLBACK(drawer), reveal);
            g_signal_connect(b, "leave-notify-event", G_CALLBACK(drawer), reveal);
            if (i != BATTERY) {
                gtk_widget_add_events(b, GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
                g_signal_connect(b, "scroll-event", G_CALLBACK(scroll), GINT_TO_POINTER(i));
            }
        }
        apply(bar, i, NULL);
    }
    GtkWidget *power = gtk_button_new_with_label("󰐥");
    gtk_widget_set_name(power, "power");
    atk_object_set_name(gtk_widget_get_accessible(power), "Power and session");
    g_signal_connect(power, "clicked", G_CALLBACK(session_menu), NULL);
    gtk_container_add(GTK_CONTAINER(box), power);
}

static guint clock_timer;
static gboolean tick(gpointer unused G_GNUC_UNUSED) {
    g_autoptr(GDateTime) now = g_date_time_new_now_local();
    g_autofree char *date = g_date_time_format(now, "%a %d %b");
    g_autofree char *clock = g_date_time_format(now, preference("clock-format", 24) == 12 ? "%I:%M %p" : "%H:%M");
    g_autofree char *tip = g_date_time_format(now, "%A, %d %B %Y\nWeek %V · Day %j");
    g_autofree char *time_tip = g_date_time_format(now, "%A · %I:%M %p\nClick: calendar · Middle: session");
    publish(DATE, date, tip, NULL, NULL);
    publish(CLOCK, clock, time_tip, NULL, NULL);
    clock_timer = g_timeout_add(60000 - g_date_time_get_second(now)*1000 - g_date_time_get_microsecond(now)/1000, tick, NULL);
    return G_SOURCE_REMOVE;
}

static void read_status(GFileMonitor *monitor G_GNUC_UNUSED, GFile *file, GFile *other G_GNUC_UNUSED,
                        GFileMonitorEvent event G_GNUC_UNUSED, gpointer data) {
    g_autofree char *value = NULL;
    if (!g_file_load_contents(file, NULL, &value, NULL, NULL, NULL)) return;
    g_strstrip(value);
    if (g_str_equal((const char *)data, "weather")) {
        bar_weather(value);
    } else {
        /* The notification service owns this setting, including changes from Super+N. */
        dnd = g_str_equal(value, "on");
        for (GList *it = bars; it; it = it->next) bell_state(((Bar *)it->data)->bell);
    }
}

static void watch_status(const char *path, const char *name) {
    g_autoptr(GFile) file = g_file_new_for_path(path);
    GFileMonitor *monitor = g_file_monitor_file(file, 0, NULL, NULL);
    if (monitor) g_signal_connect(monitor, "changed", G_CALLBACK(read_status), (gpointer)name);
    read_status(monitor, file, NULL, 0, (gpointer)name);
}

static gboolean weather(gpointer unused G_GNUC_UNUSED) {
    bar_launch("weather", NULL);
    return G_SOURCE_CONTINUE;
}

static void battery_devices(UpClient *client) {
    g_clear_pointer(&batteries, g_ptr_array_unref);
    batteries = up_client_get_devices2(client);
}

static void battery(UpDevice *device) {
    gboolean present;
    UpDeviceState state;
    double percent, rate;
    gint64 empty, full;
    g_object_get(device, "is-present", &present, "percentage", &percent, "state", &state,
        "energy-rate", &rate, "time-to-empty", &empty, "time-to-full", &full, NULL);
    if (!present) { publish(BATTERY, NULL, NULL, NULL, NULL); return; }
    int n = CLAMP(lround(percent), 0, 100);
    gboolean charging = state == UP_DEVICE_STATE_CHARGING;
    gboolean drawing = state == UP_DEVICE_STATE_DISCHARGING;
    const char *icons[] = {"󰂎","󰁺","󰁻","󰁼","󰁽","󰁾","󰁿","󰂀","󰂁","󰂂","󰁹"};
    const char *icon = charging ? "󰂄" : n == 100 ? icons[10] : drawing ? icons[MIN(9, (n + 5)/10)] : "";
    g_autofree char *markup = g_strdup_printf("<span font='Fuji Status, Symbols Nerd Font 14px @BATT=%d'>%s</span>", n, icon);
    g_autofree char *amount = g_strdup_printf("%d%%", n);
    long minutes = (charging ? full : empty) / 60;
    g_autofree char *eta = minutes > 0 ? g_strdup_printf(" · %ldh %02ldm %s", minutes/60, minutes%60, charging ? "to full" : "left") : NULL;
    g_autofree char *tip = g_strdup_printf("Battery: %s · %s%s\n%.1f W · Click: battery & power", amount,
                                         up_device_state_to_string(state), eta ? eta : "", rate);
    g_autoptr(GString) details = g_string_new(tip);
    for (guint i = 0; batteries && i < batteries->len; i++) {
        double health;
        int cycles;
        UpDeviceKind kind;
        gboolean system;
        g_object_get(batteries->pdata[i], "kind", &kind, "power-supply", &system,
                     "capacity", &health, "charge-cycles", &cycles, NULL);
        if (kind != UP_DEVICE_KIND_BATTERY || !system || health <= 0) continue;
        g_string_append_printf(details, "\nHealth: %.1f%%", health);
        if (cycles >= 0) g_string_append_printf(details, " · %d cycles", cycles);
    }
    publish(BATTERY, markup, details->str, drawing && n <= 10 ? "critical" :
            drawing && n <= 25 ? "warning" : NULL, amount);
}

static gboolean flag(GDBusProxy *proxy, const char *name) {
    g_autoptr(GVariant) value = g_dbus_proxy_get_cached_property(proxy, name);
    return value && g_variant_get_boolean(value);
}

static void bluetooth(void) {
    g_autolist(GDBusObject) objects = bluez ? g_dbus_object_manager_get_objects(bluez) : NULL;
    gboolean available = FALSE, on = FALSE;
    g_autoptr(GString) devices = g_string_new(NULL);
    for (GList *it = objects; it; it = it->next) {
        g_autoptr(GDBusProxy) adapter = (GDBusProxy *)g_dbus_object_get_interface(it->data, "org.bluez.Adapter1");
        if (adapter) {
            available = TRUE;
            on |= flag(adapter, "Powered");
        }
        g_autoptr(GDBusProxy) device = (GDBusProxy *)g_dbus_object_get_interface(it->data, "org.bluez.Device1");
        if (!device || !flag(device, "Connected")) continue;
        g_autoptr(GVariant) name = g_dbus_proxy_get_cached_property(device, "Alias");
        if (name) g_string_append_printf(devices, "\n%s", g_variant_get_string(name, NULL));
        g_autoptr(GDBusProxy) bat = (GDBusProxy *)g_dbus_object_get_interface(it->data, "org.bluez.Battery1");
        g_autoptr(GVariant) value = bat ? g_dbus_proxy_get_cached_property(bat, "Percentage") : NULL;
        if (value) g_string_append_printf(devices, " · %u%%", g_variant_get_byte(value));
    }
    if (!available) {
        publish(BLUETOOTH, NULL, NULL, NULL, NULL);
        return;
    }
    g_autofree char *tip = g_strdup_printf("Bluetooth: %s%s\nLeft: devices · Right: toggle",
                                          on ? "On" : "Off", devices->str);
    publish(BLUETOOTH, !on ? "󰂲" : devices->len ? "󰂱" : "󰂯", tip,
            !on ? "off" : devices->len ? "connected" : NULL, NULL);
}

static void connectivity(void) {
    static NMDevice *last_device;
    static NMAccessPoint *last;
    static NMIPConfig *last_ip;
    NMActiveConnection *active = nm_client_get_primary_connection(network);
    const GPtrArray *devices = active ? nm_active_connection_get_devices(active) : NULL;
    NMDevice *dev = devices && devices->len ? devices->pdata[0] : NULL;
    if (dev != last_device) {
        if (last_device) g_signal_handlers_disconnect_by_func(last_device, connectivity, NULL);
        g_set_object(&last_device, dev);
        if (dev) {
            g_signal_connect(dev, "notify::ip4-config", G_CALLBACK(connectivity), NULL);
            g_signal_connect(dev, "notify::ip6-config", G_CALLBACK(connectivity), NULL);
            if (NM_IS_DEVICE_WIFI(dev))
                g_signal_connect(dev, "notify::active-access-point", G_CALLBACK(connectivity), NULL);
        }
    }
    NMAccessPoint *ap = NM_IS_DEVICE_WIFI(dev) ? nm_device_wifi_get_active_access_point(NM_DEVICE_WIFI(dev)) : NULL;
    NMIPConfig *ip = dev ? nm_device_get_ip4_config(dev) : NULL;
    if (!ip && dev) ip = nm_device_get_ip6_config(dev);
    if (last != ap) {
        if (last) g_signal_handlers_disconnect_by_func(last, connectivity, NULL);
        g_set_object(&last, ap);
        if (ap) g_signal_connect(ap, "notify::strength", G_CALLBACK(connectivity), NULL);
    }
    if (last_ip != ip) {
        if (last_ip) g_signal_handlers_disconnect_by_func(last_ip, connectivity, NULL);
        g_set_object(&last_ip, ip);
        if (ip) g_signal_connect(ip, "notify", G_CALLBACK(connectivity), NULL);
    }
    const GPtrArray *interfaces = nm_client_get_devices(network);
    has_wifi = FALSE;
    for (guint i = 0; i < interfaces->len; i++) {
        if (NM_IS_DEVICE_WIFI(interfaces->pdata[i])) {
            has_wifi = TRUE;
            break;
        }
    }
    gboolean wifi_off = has_wifi && !nm_client_wireless_get_enabled(network);
    const char *icons[] = {"󰤟","󰤢","󰤥","󰤨"};
    const char *icon = dev ? "󰈀" : !has_wifi ? "󰈂" : wifi_off ? "󰤮" : "󰤯";
    g_autoptr(GString) tip = g_string_new(NULL);
    if (ap) {
        int strength = nm_access_point_get_strength(ap);
        icon = icons[MIN(3, strength/25)];
        g_string_append_printf(tip, "Wi-Fi: %s · %d%% · %.1f GHz", nm_active_connection_get_id(active),
                               strength, nm_access_point_get_frequency(ap) / 1000.);
    } else if (dev) g_string_append_printf(tip, "Network: %s", nm_device_get_iface(dev));
    else g_string_append(tip, wifi_off ? "Wi-Fi off" : "Disconnected");
    if (ip) {
        GPtrArray *addresses = nm_ip_config_get_addresses(ip);
        if (addresses->len) g_string_append_printf(tip, "\n%s/%u", nm_ip_address_get_address(addresses->pdata[0]),
                                                  nm_ip_address_get_prefix(addresses->pdata[0]));
        if (nm_ip_config_get_gateway(ip)) g_string_append_printf(tip, " · Gateway: %s", nm_ip_config_get_gateway(ip));
    }
    g_string_append(tip, "\nLeft: networks");
    if (has_wifi) g_string_append(tip, " · Right: toggle Wi-Fi");
    publish(NETWORK, icon, tip->str, dev ? NULL : wifi_off ? "disabled" : "disconnected", NULL);
}

static pa_glib_mainloop *loop;
static pa_context *pulse;
static char *defaults[2];

static void audio(Module module, const char *name, const char *desc, const pa_cvolume *volume, gboolean mute, const char *port) {
    if (g_strcmp0(name, defaults[module - OUTPUT])) return;
    int percent = lround(100. * pa_cvolume_avg(volume) / PA_VOLUME_NORM);
    const char *icon = module == INPUT ? (mute ? "󰍭" : "󰍬") :
                       mute ? "󰝟" : percent < 34 ? "󰕿" : percent < 67 ? "󰖀" : "󰕾";
    if (port && strstr(port, "headphone")) icon = mute ? "󰟎" : "󰋋";
    if (port && strstr(port, "headset")) icon = mute ? "󰋐" : "󰋎";
    g_autofree char *amount = g_strdup_printf("%d%%", percent);
    g_autofree char *tip = g_strdup_printf("%s · %s%s\nLeft: mute · Right: mixer · Scroll: ±5%%%s",
        desc, amount, mute ? " · muted" : "", module == OUTPUT ? " · Middle: media" : "");
    publish(module, icon, tip, mute ? "muted" : NULL, amount);
}

static void sink(pa_context *c G_GNUC_UNUSED, const pa_sink_info *i, int end, void *data G_GNUC_UNUSED) {
    if (!end) audio(OUTPUT, i->name, i->description, &i->volume, i->mute, i->active_port ? i->active_port->name : NULL);
}

static void source(pa_context *c G_GNUC_UNUSED, const pa_source_info *i, int end, void *data G_GNUC_UNUSED) {
    if (!end) audio(INPUT, i->name, i->description, &i->volume, i->mute, NULL);
}

static void finish(pa_operation *op) {
    if (op) pa_operation_unref(op);
}

static void server(pa_context *c, const pa_server_info *i, void *data G_GNUC_UNUSED) {
    if (!i) return;
    g_free(defaults[0]); g_free(defaults[1]);
    defaults[0] = g_strdup(i->default_sink_name);
    defaults[1] = g_strdup(i->default_source_name);
    if (defaults[0]) finish(pa_context_get_sink_info_by_name(c, defaults[0], sink, NULL));
    if (defaults[1]) finish(pa_context_get_source_info_by_name(c, defaults[1], source, NULL));
}

static void change(pa_context *c, pa_subscription_event_type_t type, guint32 index, void *data G_GNUC_UNUSED) {
    if ((type & PA_SUBSCRIPTION_EVENT_TYPE_MASK) == PA_SUBSCRIPTION_EVENT_REMOVE) return;
    switch (type & PA_SUBSCRIPTION_EVENT_FACILITY_MASK) {
    case PA_SUBSCRIPTION_EVENT_SINK: finish(pa_context_get_sink_info_by_index(c, index, sink, NULL)); break;
    case PA_SUBSCRIPTION_EVENT_SOURCE: finish(pa_context_get_source_info_by_index(c, index, source, NULL)); break;
    case PA_SUBSCRIPTION_EVENT_SERVER: finish(pa_context_get_server_info(c, server, NULL)); break;
    }
}

static gboolean connect_audio(gpointer unused);

static void audio_state(pa_context *c, void *data G_GNUC_UNUSED) {
    switch (pa_context_get_state(c)) {
    case PA_CONTEXT_READY:
        pa_context_set_subscribe_callback(c, change, NULL);
        finish(pa_context_subscribe(c, PA_SUBSCRIPTION_MASK_SINK | PA_SUBSCRIPTION_MASK_SOURCE |
                                    PA_SUBSCRIPTION_MASK_SERVER, NULL, NULL));
        finish(pa_context_get_server_info(c, server, NULL));
        break;
    case PA_CONTEXT_FAILED: case PA_CONTEXT_TERMINATED:
        pa_context_set_state_callback(c, NULL, NULL);
        publish(OUTPUT, NULL, NULL, NULL, NULL);
        publish(INPUT, NULL, NULL, NULL, NULL);
        g_timeout_add_seconds(3, connect_audio, NULL);
        break;
    default: break;
    }
}

static gboolean connect_audio(gpointer unused G_GNUC_UNUSED) {
    if (pulse) pa_context_unref(pulse);
    pulse = pa_context_new(pa_glib_mainloop_get_api(loop), "Fuji Bar");
    pa_context_set_state_callback(pulse, audio_state, NULL);
    pa_context_connect(pulse, NULL, PA_CONTEXT_NOFAIL, NULL);
    return G_SOURCE_REMOVE;
}

static void preferences_changed(void) {
    if (clock_timer) g_source_remove(clock_timer);
    tick(NULL);
    for (GList *it = bars; it; it = it->next)
        for (int i = 0; i < MODULES; i++) apply(it->data, i, NULL);
}

void status_start(void) {
    stay = g_simple_action_new_stateful("awake", NULL, g_variant_new_boolean(FALSE));
    g_simple_action_set_enabled(stay, FALSE);
    g_signal_connect(stay, "activate", G_CALLBACK(toggle_coffee), NULL);
    g_signal_connect(stay, "change-state", G_CALLBACK(set_awake), NULL);
    g_action_map_add_action(G_ACTION_MAP(g_application_get_default()), G_ACTION(stay));
    g_bus_watch_name(G_BUS_TYPE_SESSION, SAVER, 0, idle_ready, idle_gone, NULL, NULL);
    g_bus_watch_name(G_BUS_TYPE_SYSTEM, "org.freedesktop.login1", 0, login_ready, login_gone, NULL, NULL);
    watch_preferences(G_OBJECT(g_application_get_default()), preferences_changed);
    g_autofree char *weather_path = g_build_filename(g_get_user_cache_dir(), "fuji", "weather", NULL);
    g_autofree char *dnd_path = mode_path("dnd");
    watch_status(weather_path, "weather");
    watch_status(dnd_path, "dnd");
    weather(NULL);
    g_timeout_add_seconds(1800, weather, NULL);
    UpClient *upower = up_client_new();
    UpDevice *device = upower ? up_client_get_display_device(upower) : NULL;
    if (device) {
        battery_devices(upower);
        g_signal_connect(upower, "device-added", G_CALLBACK(battery_devices), NULL);
        g_signal_connect(upower, "device-removed", G_CALLBACK(battery_devices), NULL);
        g_signal_connect(device, "notify", G_CALLBACK(battery), NULL);
        battery(device);
    }
    bluez = g_dbus_object_manager_client_new_for_bus_sync(G_BUS_TYPE_SYSTEM, 0, "org.bluez", "/",
                                                          NULL, NULL, NULL, NULL, NULL);
    if (bluez) {
        g_signal_connect(bluez, "object-added", G_CALLBACK(bluetooth), NULL);
        g_signal_connect(bluez, "object-removed", G_CALLBACK(bluetooth), NULL);
        g_signal_connect(bluez, "interface-added", G_CALLBACK(bluetooth), NULL);
        g_signal_connect(bluez, "interface-removed", G_CALLBACK(bluetooth), NULL);
        g_signal_connect(bluez, "interface-proxy-properties-changed", G_CALLBACK(bluetooth), NULL);
    }
    bluetooth();
    network = nm_client_new(NULL, NULL);
    if (network) {
        g_signal_connect(network, "notify::devices", G_CALLBACK(connectivity), NULL);
        g_signal_connect(network, "notify::primary-connection", G_CALLBACK(connectivity), NULL);
        g_signal_connect(network, "notify::active-connections", G_CALLBACK(connectivity), NULL);
        g_signal_connect(network, "notify::wireless-enabled", G_CALLBACK(connectivity), NULL);
        g_signal_connect(network, "notify::connectivity", G_CALLBACK(connectivity), NULL);
        connectivity();
    }
    loop = pa_glib_mainloop_new(NULL);
    connect_audio(NULL);
}
