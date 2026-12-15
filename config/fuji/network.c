#include "settings.h"
#include <NetworkManager.h>

enum { NEARBY, SAVED, INTERFACES, PAGES };
enum { ETHERNET, WIFI };
typedef struct {
    GtkWidget *name, *address, *gateway, *quality, *badge, *manage, *action, *body, *offline;
    NMDevice *device;
} Card;

static NMClient *client;
static Card cards[2];
static GtkWidget *summary, *toggle, *scan, *tabs[PAGES], *stack, *browser, *list, *hidden, *editor;
static GtkWidget *columns, *extras;
static GtkWidget *password, *network, *security, *automatic, *priority;
static NMAccessPoint *pending;
static NMRemoteConnection *editing;
static int page;
static guint queued;
static GPtrArray *watched;

static void schedule(void);
static void show_page(int index);

static void style(GtkWidget *widget, const char *name) {
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), name);
}

static void label(GtkWidget *widget, const char *value) {
    gtk_label_set_text(GTK_LABEL(widget), value);
    gtk_widget_set_tooltip_text(widget, value);
}

static GtkWidget *action(GtkWidget *line, const char *title, GCallback callback, GObject *object) {
    GtkWidget *b = button(line, title, callback, object);
    g_object_set_data_full(G_OBJECT(b), "subject", g_object_ref(object), g_object_unref);
    gtk_widget_set_size_request(b, 106, -1);
    return b;
}

static GtkWidget *item(void) {
    GtkWidget *line = row(list);
    style(line, "net-row");
    return line;
}

static NMDeviceWifi *wifi(void) {
    return cards[WIFI].device ? NM_DEVICE_WIFI(cards[WIFI].device) : NULL;
}

static gboolean radio_on(void) {
    return nm_client_wireless_get_enabled(client) && nm_client_wireless_hardware_get_enabled(client);
}

static gboolean saved_profile(NMConnection *profile) {
    return nm_connection_is_type(profile, NM_SETTING_WIRED_SETTING_NAME) ||
           nm_connection_is_type(profile, NM_SETTING_WIRELESS_SETTING_NAME);
}

static NMActiveConnection *active_profile(NMConnection *profile) {
    const GPtrArray *active = nm_client_get_active_connections(client);
    for (guint i = 0; i < active->len; i++)
        if (nm_active_connection_get_connection(active->pdata[i]) == NM_REMOTE_CONNECTION(profile))
            return active->pdata[i];
    return NULL;
}

static char *ssid(NMAccessPoint *ap) {
    GBytes *bytes = nm_access_point_get_ssid(ap);
    if (!bytes || !g_bytes_get_size(bytes)) return g_strdup("Hidden network");
    return nm_utils_ssid_to_utf8(g_bytes_get_data(bytes, NULL), g_bytes_get_size(bytes));
}

static const char *band(NMAccessPoint *ap) {
    guint mhz = nm_access_point_get_frequency(ap);
    if (mhz >= 57000) return "60 GHz";
    if (mhz >= 5925) return "6 GHz";
    if (mhz >= 4900) return "5 GHz";
    return mhz ? "2.4 GHz" : "—";
}

static const char *auth(NMAccessPoint *ap) {
    guint flags = nm_access_point_get_rsn_flags(ap) | nm_access_point_get_wpa_flags(ap);
    if (flags & (NM_802_11_AP_SEC_KEY_MGMT_802_1X | NM_802_11_AP_SEC_KEY_MGMT_EAP_SUITE_B_192))
        return "Enterprise";
    if (flags & NM_802_11_AP_SEC_KEY_MGMT_SAE) return "WPA3";
    if (flags & NM_802_11_AP_SEC_KEY_MGMT_PSK) return nm_access_point_get_rsn_flags(ap) ? "WPA2" : "WPA";
    if (flags & (NM_802_11_AP_SEC_KEY_MGMT_OWE | NM_802_11_AP_SEC_KEY_MGMT_OWE_TM)) return "OWE";
    return nm_access_point_get_flags(ap) & NM_802_11_AP_FLAGS_PRIVACY ? "Secured" : "Open";
}

static void close_editor(void) {
    if (!editor) return;
    if (password) gtk_entry_set_text(GTK_ENTRY(password), "");
    gtk_stack_set_visible_child(GTK_STACK(stack), browser);
    gtk_widget_destroy(editor);
    editor = password = network = security = automatic = priority = NULL;
    g_clear_object(&pending);
    g_clear_object(&editing);
    page_status(NETWORK_PAGE, "");
    gtk_widget_grab_focus(tabs[page]);
}

static void begin_editor(const char *title) {
    close_editor();
    page_status(NETWORK_PAGE, "");
    editor = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_stack_add_named(GTK_STACK(stack), editor, "editor");
    style(caption(editor, title), "net-name");
}

static void open_editor(GtkWidget *focus) {
    gtk_widget_show_all(editor);
    gtk_stack_set_visible_child(GTK_STACK(stack), editor);
    gtk_widget_grab_focus(focus);
}

static void done(GObject *object, GAsyncResult *res, gpointer operation) {
    if (!window) return;
    g_autoptr(GError) error = NULL;
    g_autoptr(NMActiveConnection) connection = NULL;
    const char *op = operation;
    if (g_str_equal(op, "scan"))
        nm_device_wifi_request_scan_finish(NM_DEVICE_WIFI(object), res, &error);
    else if (g_str_equal(op, "disconnect"))
        nm_device_disconnect_finish(NM_DEVICE(object), res, &error);
    else if (g_str_equal(op, "deactivate"))
        nm_client_deactivate_connection_finish(client, res, &error);
    else if (g_str_equal(op, "activate"))
        connection = nm_client_activate_connection_finish(client, res, &error);
    else if (g_str_equal(op, "new"))
        connection = nm_client_add_and_activate_connection_finish(client, res, &error);
    else if (g_str_equal(op, "forget"))
        nm_remote_connection_delete_finish(NM_REMOTE_CONNECTION(object), res, &error);
    else if (g_str_equal(op, "save")) {
        g_autoptr(GVariant) reply = nm_remote_connection_update2_finish(NM_REMOTE_CONNECTION(object), res, &error);
    } else if (nm_client_dbus_set_property_finish(client, res, &error))
        fuji_notify(g_str_equal(op, "on") ? WIFI_ON : WIFI_OFF);
    page_status(NETWORK_PAGE, error ? error->message : "");
    schedule();
}

static void radio(void) {
    gboolean on = !nm_client_wireless_get_enabled(client);
    nm_client_dbus_set_property(client, NM_DBUS_PATH, NM_DBUS_INTERFACE, "WirelessEnabled",
                                g_variant_new_boolean(on), -1, NULL, done, on ? "on" : "off");
}

static void refresh(void) {
    if (!wifi() || !radio_on()) return;
    page_status(NETWORK_PAGE, "");
    nm_device_wifi_request_scan_async(wifi(), NULL, done, "scan");
}

static void activate_profile(GtkButton *b G_GNUC_UNUSED, NMConnection *profile) {
    NMActiveConnection *active = active_profile(profile);
    page_status(NETWORK_PAGE, "");
    if (active) nm_client_deactivate_connection_async(client, active, NULL, done, "deactivate");
    else nm_client_activate_connection_async(client, profile, NULL, NULL, NULL, done, "activate");
}

static GtkWidget *entry(GtkWidget *box, const char *hint, gboolean secret) {
    GtkWidget *field = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(field), hint);
    gtk_entry_set_visibility(GTK_ENTRY(field), !secret);
    gtk_box_pack_start(GTK_BOX(box), field, TRUE, TRUE, 0);
    return field;
}

static gboolean valid_secret(const char *key, const char *secret) {
    if (g_str_equal(key, "sae") ? (*secret && strlen(secret) <= 63) : nm_utils_wpa_psk_valid(secret))
        return TRUE;
    page_status(NETWORK_PAGE, "Enter a valid Wi-Fi password.");
    return FALSE;
}

static void save_profile(void) {
    g_autoptr(NMConnection) copy = nm_simple_connection_new_clone(NM_CONNECTION(editing));
    NMSettingConnection *settings = nm_connection_get_setting_connection(copy);
    gtk_spin_button_update(GTK_SPIN_BUTTON(priority));
    g_object_set(settings, NM_SETTING_CONNECTION_AUTOCONNECT, gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(automatic)),
                 NM_SETTING_CONNECTION_AUTOCONNECT_PRIORITY, gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(priority)), NULL);
    if (password && *gtk_entry_get_text(GTK_ENTRY(password))) {
        const char *secret = gtk_entry_get_text(GTK_ENTRY(password));
        NMSettingWirelessSecurity *sec = nm_connection_get_setting_wireless_security(copy);
        if (!valid_secret(nm_setting_wireless_security_get_key_mgmt(sec), secret)) return;
        g_object_set(sec, NM_SETTING_WIRELESS_SECURITY_PSK, secret, NULL);
    }
    nm_remote_connection_update2(editing, nm_connection_to_dbus(copy, NM_CONNECTION_SERIALIZE_ALL),
                                 NM_SETTINGS_UPDATE2_FLAG_TO_DISK, NULL, NULL, done, "save");
    close_editor();
}

static void forget(GtkButton *b) {
    if (!g_object_get_data(G_OBJECT(b), "confirm")) {
        gtk_button_set_label(b, "Confirm forget");
        g_object_set_data(G_OBJECT(b), "confirm", GINT_TO_POINTER(1));
        return;
    }
    nm_remote_connection_delete_async(editing, NULL, done, "forget");
    close_editor();
}

static void manage(GtkButton *b G_GNUC_UNUSED, NMConnection *profile) {
    begin_editor(nm_connection_get_id(profile));
    editing = g_object_ref(NM_REMOTE_CONNECTION(profile));
    NMSettingConnection *settings = nm_connection_get_setting_connection(profile);
    GtkWidget *line = row(editor);
    automatic = gtk_toggle_button_new_with_label("Auto-connect");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(automatic), nm_setting_connection_get_autoconnect(settings));
    gtk_container_add(GTK_CONTAINER(line), automatic);
    fuji_label(line, "Priority", "muted");
    priority = gtk_spin_button_new_with_range(-999, 999, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(priority), nm_setting_connection_get_autoconnect_priority(settings));
    gtk_container_add(GTK_CONTAINER(line), priority);
    fuji_label(line, "Higher values connect first", "muted");
    NMSettingWirelessSecurity *sec = nm_connection_get_setting_wireless_security(profile);
    const char *key = sec ? nm_setting_wireless_security_get_key_mgmt(sec) : NULL;
    if (!g_strcmp0(key, "sae") || !g_strcmp0(key, "wpa-psk"))
        password = entry(row(editor), "New password · leave blank to keep current", TRUE);
    line = row(editor);
    button(line, "Forget", G_CALLBACK(forget), NULL);
    caption(line, "");
    button(line, "Cancel", G_CALLBACK(close_editor), NULL);
    button(line, "Save", G_CALLBACK(save_profile), NULL);
    open_editor(automatic);
}

static void join(void) {
    if (!wifi() || !radio_on()) { page_status(NETWORK_PAGE, "Wi-Fi unavailable"); return; }
    const char *key;
    g_autoptr(GBytes) bytes = NULL;
    if (pending) {
        guint flags = nm_access_point_get_rsn_flags(pending) | nm_access_point_get_wpa_flags(pending);
        key = flags & NM_802_11_AP_SEC_KEY_MGMT_PSK ? "wpa-psk" : "sae";
        bytes = g_bytes_ref(nm_access_point_get_ssid(pending));
    } else {
        const char *name = gtk_entry_get_text(GTK_ENTRY(network));
        if (!*name || strlen(name) > 32) { page_status(NETWORK_PAGE, "Network names must be 1–32 bytes."); return; }
        bytes = g_bytes_new(name, strlen(name));
        key = gtk_combo_box_get_active_id(GTK_COMBO_BOX(security));
    }
    g_autoptr(NMConnection) profile = nm_simple_connection_new();
    NMSetting *wireless = nm_setting_wireless_new();
    g_object_set(wireless, "ssid", bytes, "hidden", !pending, NULL);
    nm_connection_add_setting(profile, wireless);
    if (!g_str_equal(key, "open")) {
        const char *secret = gtk_entry_get_text(GTK_ENTRY(password));
        if (!valid_secret(key, secret)) return;
        NMSetting *sec = nm_setting_wireless_security_new();
        g_object_set(sec, "key-mgmt", key, "psk", secret, NULL);
        nm_connection_add_setting(profile, sec);
    }
    nm_client_add_and_activate_connection_async(client, profile, NM_DEVICE(wifi()),
        pending ? nm_object_get_path(NM_OBJECT(pending)) : NULL, NULL, done, "new");
    close_editor();
}

static void security_changed(GtkComboBox *combo) {
    gtk_widget_set_sensitive(password, g_strcmp0(gtk_combo_box_get_active_id(combo), "open") != 0);
}

static void join_form(NMAccessPoint *ap) {
    g_autofree char *title = ap ? ssid(ap) : g_strdup("Join hidden network");
    begin_editor(title);
    if (ap) pending = g_object_ref(ap);
    else {
        GtkWidget *line = row(editor);
        network = entry(line, "Network name", FALSE);
        security = gtk_combo_box_text_new();
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(security), "wpa-psk", "WPA2 Personal");
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(security), "sae", "WPA3 Personal");
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(security), "open", "Open");
        gtk_combo_box_set_active(GTK_COMBO_BOX(security), 0);
        gtk_container_add(GTK_CONTAINER(line), security);
        g_signal_connect(security, "changed", G_CALLBACK(security_changed), NULL);
    }
    password = entry(row(editor), "Password", TRUE);
    g_signal_connect(password, "activate", G_CALLBACK(join), NULL);
    GtkWidget *line = row(editor);
    button(line, "Join", G_CALLBACK(join), NULL);
    button(line, "Cancel", G_CALLBACK(close_editor), NULL);
    open_editor(ap ? password : network);
}

static void join_hidden(void) {
    join_form(NULL);
}

static NMConnection *saved_ap(NMAccessPoint *ap) {
    const GPtrArray *profiles = nm_device_get_available_connections(NM_DEVICE(wifi()));
    for (guint i = 0; i < profiles->len; i++)
        if (nm_access_point_connection_valid(ap, profiles->pdata[i])) return profiles->pdata[i];
    return NULL;
}

static void choose(GtkButton *b G_GNUC_UNUSED, NMAccessPoint *ap) {
    if (!wifi() || !radio_on()) return;
    page_status(NETWORK_PAGE, "");
    const char *path = nm_object_get_path(NM_OBJECT(ap));
    NMConnection *profile = saved_ap(ap);
    const char *mode = auth(ap);
    if (profile) {
        nm_client_activate_connection_async(client, profile, NM_DEVICE(wifi()), path, NULL, done, "activate");
    } else if (g_str_equal(mode, "Open") || g_str_equal(mode, "OWE")) {
        nm_client_add_and_activate_connection_async(client, NULL, NM_DEVICE(wifi()), path, NULL, done, "new");
    } else if (g_str_has_prefix(mode, "WPA")) join_form(ap);
    else page_status(NETWORK_PAGE, "This network needs a saved NetworkManager profile.");
}

static const char *device_state(NMDevice *device) {
    if (!device) return "No adapter";
    switch (nm_device_get_state(device)) {
    case NM_DEVICE_STATE_UNMANAGED: return "Unmanaged";
    case NM_DEVICE_STATE_UNAVAILABLE:
        return NM_IS_DEVICE_ETHERNET(device) && !nm_device_ethernet_get_carrier(NM_DEVICE_ETHERNET(device)) ?
               "Cable unplugged" : "Unavailable";
    case NM_DEVICE_STATE_DISCONNECTED: return "Disconnected";
    case NM_DEVICE_STATE_ACTIVATED: return "Connected";
    case NM_DEVICE_STATE_DEACTIVATING: return "Disconnecting…";
    case NM_DEVICE_STATE_FAILED: return "Connection failed";
    case NM_DEVICE_STATE_NEED_AUTH: return "Authentication required";
    case NM_DEVICE_STATE_UNKNOWN: return "Unknown";
    default: return "Connecting…";
    }
}

/* Keep the address and gateway from the same interface and address family.
 * A secondary connection may have its own gateway, or none at all. */
static NMIPConfig *ip_config(NMDevice *device) {
    if (!device || nm_device_get_state(device) != NM_DEVICE_STATE_ACTIVATED) return NULL;
    NMIPConfig *ip = nm_device_get_ip4_config(device);
    if (!ip || !nm_ip_config_get_addresses(ip)->len) ip = nm_device_get_ip6_config(device);
    return ip;
}

static const char *address(NMIPConfig *ip) {
    GPtrArray *addresses = ip ? nm_ip_config_get_addresses(ip) : NULL;
    return addresses && addresses->len ? nm_ip_address_get_address(addresses->pdata[0]) : NULL;
}

static void copy_address(GtkButton *b) {
    const char *value = g_object_get_data(G_OBJECT(b), "address");
    if (value) gtk_clipboard_set_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD), value, -1);
}

static void set_address(GtkWidget *b, const char *value) {
    GtkLabel *text = GTK_LABEL(gtk_bin_get_child(GTK_BIN(b)));
    g_autofree char *display = value ? g_strdup_printf("%s  ", value) : g_strdup("—");
    gtk_label_set_text(text, display);
    gtk_widget_set_sensitive(b, value != NULL);
    gtk_widget_set_tooltip_text(b, value);
    g_object_set_data_full(G_OBJECT(b), "address", g_strdup(value), g_free);
}

static GtkWidget *address_button(GtkWidget *line, const char *name) {
    if (name) {
        GtkWidget *key = fuji_label(line, name, "muted");
        gtk_widget_set_size_request(key, 62, -1);
    }
    GtkWidget *b = button(line, "—", G_CALLBACK(copy_address), NULL);
    style(b, "net-copy");
    GtkLabel *text = GTK_LABEL(gtk_bin_get_child(GTK_BIN(b)));
    gtk_label_set_ellipsize(text, PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_xalign(text, 0);
    gtk_widget_set_hexpand(b, TRUE);
    return b;
}

static void card_action(GtkButton *b G_GNUC_UNUSED, Card *card) {
    NMDevice *device = card->device;
    if (!device) return;
    page_status(NETWORK_PAGE, "");
    if (nm_device_get_active_connection(device)) {
        nm_device_disconnect_async(device, NULL, done, "disconnect");
    } else if (card == &cards[WIFI]) {
        show_page(NEARBY);
        refresh();
    } else {
        const GPtrArray *profiles = nm_device_get_available_connections(device);
        if (profiles->len == 1)
            nm_client_activate_connection_async(client, profiles->pdata[0], device, NULL, NULL, done, "activate");
        else if (profiles->len) show_page(SAVED);
        else nm_client_add_and_activate_connection_async(client, NULL, device, NULL, NULL, done, "new");
    }
}

static void card_manage(GtkButton *b G_GNUC_UNUSED, Card *card) {
    NMActiveConnection *active = card->device ? nm_device_get_active_connection(card->device) : NULL;
    NMRemoteConnection *profile = active ? nm_active_connection_get_connection(active) : NULL;
    if (profile && saved_profile(NM_CONNECTION(profile))) manage(NULL, NM_CONNECTION(profile));
    else show_page(SAVED);
}

static void build_card(GtkWidget *parent, int type) {
    Card *card = &cards[type];
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    style(box, "net-card");
    gtk_box_pack_start(GTK_BOX(parent), box, TRUE, TRUE, 0);
    GtkWidget *header = row(box);
    gtk_widget_set_size_request(header, -1, 30);
    fuji_label(header, type == WIFI ? "󰖩" : "󰈀", "glyph");
    style(caption(header, type == WIFI ? "Wi-Fi" : "Ethernet"), "net-heading");
    card->badge = fuji_label(header, "", "net-badge");
    if (type == WIFI) {
        toggle = button(header, "On", G_CALLBACK(radio), NULL);
        gtk_widget_set_tooltip_text(toggle, "Toggle Wi-Fi");
    }
    card->body = gtk_stack_new();
    gtk_container_add(GTK_CONTAINER(box), card->body);
    GtkWidget *details = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_stack_add_named(GTK_STACK(card->body), details, "details");
    GtkWidget *empty = empty_state(type == WIFI ? "network-wireless-disabled-symbolic" :
                                   "network-wired-disconnected-symbolic", "", 28, &card->offline);
    gtk_stack_add_named(GTK_STACK(card->body), empty, "offline");
    card->name = caption(details, "");
    style(card->name, "net-name");
    GtkWidget *ip = row(details);
    card->address = address_button(ip, "IP");
    card->quality = fuji_label(ip, "", "muted");
    card->gateway = address_button(row(details), "Gateway");
    GtkWidget *actions = row(box);
    card->manage = button(actions, "Manage  ", G_CALLBACK(card_manage), card);
    style(card->manage, "net-link");
    caption(actions, "");
    card->action = button(actions, "", G_CALLBACK(card_action), card);
}

static void update_card(int type) {
    Card *card = &cards[type];
    NMDevice *device = card->device;
    NMActiveConnection *active = device ? nm_device_get_active_connection(device) : NULL;
    gboolean online = device && nm_device_get_state(device) == NM_DEVICE_STATE_ACTIVATED;
    gboolean enabled = type != WIFI || radio_on();
    if (!enabled) active = NULL;
    const char *title = online && active ? nm_active_connection_get_id(active) : device_state(device);
    g_autofree char *name = NULL, *quality = NULL;
    gboolean ready = device && nm_device_get_managed(device) &&
                     nm_device_get_state(device) != NM_DEVICE_STATE_UNAVAILABLE;
    gboolean primary = active && (nm_active_connection_get_default(active) || nm_active_connection_get_default6(active));
    gtk_label_set_text(GTK_LABEL(card->badge), primary ? "DEFAULT" : "");
    if (type == WIFI) {
        gtk_button_set_label(GTK_BUTTON(toggle), enabled ? "On" : "Off");
        gtk_widget_set_sensitive(toggle, device && nm_client_wireless_hardware_get_enabled(client));
        GtkStyleContext *css = gtk_widget_get_style_context(toggle);
        if (enabled) gtk_style_context_add_class(css, "active");
        else gtk_style_context_remove_class(css, "active");
        NMAccessPoint *ap = wifi() ? nm_device_wifi_get_active_access_point(wifi()) : NULL;
        if (device && !enabled) title = "Wi-Fi off";
        else if (online && ap) {
            name = ssid(ap);
            title = name;
            quality = g_strdup_printf("%s · %u%%", band(ap), nm_access_point_get_strength(ap));
        }
        ready = ready && enabled;
    } else {
        if (online) {
            guint speed = nm_device_ethernet_get_speed(NM_DEVICE_ETHERNET(device));
            if (speed) quality = speed >= 1000 ? g_strdup_printf("%g Gbps", speed / 1000.) :
                                                g_strdup_printf("%u Mbps", speed);
        }
    }
    gboolean show_details = online && enabled;
    gtk_stack_set_visible_child_name(GTK_STACK(card->body), show_details ? "details" : "offline");
    label(show_details ? card->name : card->offline, title);
    gtk_label_set_text(GTK_LABEL(card->quality), quality ? quality : "");
    NMIPConfig *ip = ip_config(device);
    set_address(card->address, address(ip));
    set_address(card->gateway, ip ? nm_ip_config_get_gateway(ip) : NULL);
    gtk_widget_set_sensitive(card->action, ready);
    gtk_button_set_label(GTK_BUTTON(card->action), active ? "Disconnect" : type == WIFI ? "Find networks" : "Connect");
}

static void update_summary(void) {
    const char *state;
    switch (nm_client_get_connectivity(client)) {
    case NM_CONNECTIVITY_FULL: state = "  Online"; break;
    case NM_CONNECTIVITY_PORTAL: state = "Sign-in required"; break;
    case NM_CONNECTIVITY_LIMITED: state = "Limited connectivity"; break;
    case NM_CONNECTIVITY_NONE: state = "Offline"; break;
    default: state = nm_client_get_primary_connection(client) ? "Connected" : "Offline";
    }
    NMActiveConnection *primary = nm_client_get_primary_connection(client);
    const char *via = NULL;
    if (primary) {
        via = nm_active_connection_get_id(primary);
        for (int i = 0; i < 2; i++)
            if (cards[i].device && nm_device_get_active_connection(cards[i].device) == primary)
                via = i == WIFI ? "Wi-Fi" : "Ethernet";
    }
    g_autofree char *text = via ? g_strdup_printf("%s  ·  via %s", state, via) : g_strdup(state);
    label(summary, text);
    label(overview_controls.network, primary ? nm_active_connection_get_id(primary) : state);
    gtk_switch_set_state(GTK_SWITCH(overview_controls.wifi), nm_client_wireless_get_enabled(client));
}

static gboolean set_wifi(GtkSwitch *widget G_GNUC_UNUSED, gboolean enabled, gpointer data G_GNUC_UNUSED) {
    if (enabled == nm_client_wireless_get_enabled(client)) return FALSE;
    radio();
    return TRUE;
}

static gint strongest(gconstpointer a, gconstpointer b) {
    return nm_access_point_get_strength(*(NMAccessPoint *const *)b) -
           nm_access_point_get_strength(*(NMAccessPoint *const *)a);
}

static void nearby(void) {
    if (!wifi() || !radio_on()) {
        gtk_container_add(GTK_CONTAINER(list), empty_state("network-wireless-disabled-symbolic",
                          wifi() ? "Wi-Fi is off" : "No Wi-Fi adapter found", 52, NULL));
        return;
    }
    NMAccessPoint *current = nm_device_wifi_get_active_access_point(wifi());
    const GPtrArray *aps = nm_device_wifi_get_access_points(wifi());
    g_autoptr(GPtrArray) sorted = g_ptr_array_new();
    for (guint i = 0; i < aps->len; i++) g_ptr_array_add(sorted, aps->pdata[i]);
    g_ptr_array_sort(sorted, strongest);
    if (current) g_ptr_array_insert(sorted, 0, current);
    g_autoptr(GHashTable) seen = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    for (guint i = 0; i < sorted->len; i++) {
        NMAccessPoint *ap = sorted->pdata[i];
        if (!nm_access_point_get_ssid(ap)) continue;
        g_autofree char *name = ssid(ap);
        if (!g_hash_table_add(seen, g_strdup_printf("%s:%s", auth(ap), name))) continue;
        GtkWidget *line = item();
        int strength = nm_access_point_get_strength(ap);
        const char *bars[] = {"▂", "▂▄", "▂▄▆", "▂▄▆█"};
        gtk_widget_set_size_request(fuji_label(line, bars[MIN(strength/25, 3)], "net-signal"), 34, -1);
        g_autofree char *title = ap != current && saved_ap(ap) ? g_strdup_printf("%s  ", name) : NULL;
        GtkWidget *text = caption(line, title ? title : name);
        style(text, "net-heading");
        gtk_widget_set_tooltip_text(text, name);
        gtk_widget_set_size_request(fuji_label(line, auth(ap), "muted"), 102, -1);
        gtk_widget_set_size_request(fuji_label(line, band(ap), "muted"), 92, -1);
        g_autofree char *percent = g_strdup_printf("%d%%", strength);
        gtk_widget_set_size_request(fuji_label(line, percent, NULL), 68, -1);
        if (ap == current) {
            gboolean online = nm_device_get_state(NM_DEVICE(wifi())) == NM_DEVICE_STATE_ACTIVATED;
            GtkWidget *state = fuji_label(line, online ? "  Connected" : "Connecting…", "net-badge");
            gtk_widget_set_size_request(state, 106, -1);
        } else action(line, "Connect", G_CALLBACK(choose), G_OBJECT(ap));
    }
    if (!g_hash_table_size(seen)) fuji_label(list, "No visible networks. Try Scan.", "muted");
}

static void profiles(void) {
    const GPtrArray *connections = nm_client_get_connections(client);
    guint saved = 0;
    for (guint i = 0; i < connections->len; i++) {
        NMConnection *profile = connections->pdata[i];
        if (!saved_profile(profile)) continue;
        saved++;
        if (page != SAVED) continue;
        GtkWidget *line = item();
        gboolean wireless = nm_connection_is_type(profile, NM_SETTING_WIRELESS_SETTING_NAME);
        fuji_label(line, wireless ? "󰖩" : "󰈀", "glyph");
        GtkWidget *name = caption(line, nm_connection_get_id(profile));
        gtk_widget_set_tooltip_text(name, nm_connection_get_id(profile));
        NMActiveConnection *active = active_profile(profile);
        fuji_label(line, wireless ? "Wi-Fi" : "Ethernet", "muted");
        if (active) fuji_label(line, nm_active_connection_get_state(active) == NM_ACTIVE_CONNECTION_STATE_ACTIVATED ?
                              "Connected" : "Connecting…", "net-badge");
        action(line, "Manage", G_CALLBACK(manage), G_OBJECT(profile));
        action(line, active ? "Disconnect" : "Connect", G_CALLBACK(activate_profile), G_OBJECT(profile));
    }
    g_autofree char *saved_label = g_strdup_printf("Saved  %u", saved);
    gtk_button_set_label(GTK_BUTTON(tabs[SAVED]), saved_label);
    if (page == SAVED && !saved) fuji_label(list, "No saved connections.", "muted");
}

static const char *interface_type(NMDevice *device) {
    switch (nm_device_get_device_type(device)) {
    case NM_DEVICE_TYPE_ETHERNET: return "Ethernet";
    case NM_DEVICE_TYPE_WIFI: return "Wi-Fi";
    case NM_DEVICE_TYPE_WIFI_P2P: return "Wi-Fi Direct";
    case NM_DEVICE_TYPE_TUN:
    case NM_DEVICE_TYPE_IP_TUNNEL: return "Tunnel";
    case NM_DEVICE_TYPE_WIREGUARD: return "WireGuard";
    case NM_DEVICE_TYPE_BRIDGE: return "Bridge";
    case NM_DEVICE_TYPE_LOOPBACK: return "Loopback";
    case NM_DEVICE_TYPE_VETH: return "Virtual Ethernet";
    default: return nm_device_get_type_description(device);
    }
}

static gboolean auxiliary(NMDevice *device) {
    switch (nm_device_get_device_type(device)) {
    case NM_DEVICE_TYPE_BRIDGE:
    case NM_DEVICE_TYPE_LOOPBACK:
    case NM_DEVICE_TYPE_WIFI_P2P:
    case NM_DEVICE_TYPE_VETH:
    case NM_DEVICE_TYPE_DUMMY: return TRUE;
    default: return FALSE;
    }
}

static GtkWidget *interface_row(GtkWidget *parent, NMDevice *device) {
    GtkWidget *line = row(parent);
    style(line, device ? "iface-row" : "iface-header");
    const char *fields[] = {
        device ? nm_device_get_iface(device) : "Interface",
        device ? interface_type(device) : "Type",
        device ? device_state(device) : "Status"
    };
    const int widths[] = {192, 146, 154};
    for (guint i = 0; i < G_N_ELEMENTS(fields); i++) {
        GtkWidget *cell = fuji_label(line, fields[i], NULL);
        gtk_label_set_ellipsize(GTK_LABEL(cell), PANGO_ELLIPSIZE_END);
        gtk_label_set_max_width_chars(GTK_LABEL(cell), 1);
        gtk_widget_set_size_request(cell, widths[i], -1);
        if (!device) continue;
        gtk_widget_set_tooltip_text(cell, i ? fields[i] : nm_device_get_description(device));
        if (!i) style(cell, "net-heading");
        else if (i == 2 && nm_device_get_state(device) == NM_DEVICE_STATE_ACTIVATED)
            style(cell, "net-status");
        else style(cell, "muted");
    }
    if (device) {
        GtkWidget *ip = address_button(line, NULL);
        set_address(ip, address(ip_config(device)));
        g_object_set_data_full(G_OBJECT(ip), "subject", g_object_ref(device), g_object_unref);
    } else fuji_label(line, "IP address", NULL);
    return line;
}

static void interfaces(void) {
    const GPtrArray *devices = nm_client_get_devices(client);
    gboolean expanded = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(extras));
    guint count = 0;
    for (int pass = 0; pass < 2; pass++) {
        for (guint i = 0; i < devices->len; i++) {
            NMDevice *device = devices->pdata[i];
            if (auxiliary(device) != pass) continue;
            if (pass) {
                count++;
                if (!expanded) continue;
            }
            interface_row(list, device);
        }
    }
    g_autofree char *title = g_strdup_printf("%s  Other interfaces  (%u)", expanded ? "" : "", count);
    gtk_button_set_label(GTK_BUTTON(extras), title);
    gtk_widget_set_visible(extras, count > 0);
    if (!devices->len || (!expanded && count == devices->len))
        fuji_label(list, "No network adapters found.", "muted");
}

/* Hold references only while the corresponding devices and IP configs are
 * current. One idle callback coalesces NetworkManager's property bursts. */
static void watch(GObject *object, const char *signal) {
    g_signal_connect(object, signal, G_CALLBACK(schedule), NULL);
}

static void unwatch(gpointer object) {
    g_signal_handlers_disconnect_by_func(object, schedule, NULL);
    g_object_unref(object);
}

static void adapters(void) {
    g_ptr_array_set_size(watched, 0);
    NMDevice *selected[2] = {NULL, NULL};
    const GPtrArray *devices = nm_client_get_devices(client);
    for (guint i = 0; i < devices->len; i++) {
        NMDevice *device = devices->pdata[i];
        int type = nm_device_get_device_type(device);
        g_ptr_array_add(watched, g_object_ref(device));
        watch(G_OBJECT(device), "notify::state");
        watch(G_OBJECT(device), "notify::ip4-config");
        watch(G_OBJECT(device), "notify::ip6-config");
        watch(G_OBJECT(device), "notify::active-connection");
        NMIPConfig *configs[] = {nm_device_get_ip4_config(device), nm_device_get_ip6_config(device)};
        for (guint n = 0; n < G_N_ELEMENTS(configs); n++) {
            if (!configs[n]) continue;
            g_ptr_array_add(watched, g_object_ref(configs[n]));
            watch(G_OBJECT(configs[n]), "notify::addresses");
            watch(G_OBJECT(configs[n]), "notify::gateway");
        }
        if (type != NM_DEVICE_TYPE_ETHERNET && type != NM_DEVICE_TYPE_WIFI) continue;
        int slot = type == NM_DEVICE_TYPE_WIFI ? WIFI : ETHERNET;
        NMDevice *other = selected[slot];
        if (!other || (nm_device_get_state(other) != NM_DEVICE_STATE_ACTIVATED &&
                       (nm_device_get_state(device) == NM_DEVICE_STATE_ACTIVATED ||
                        (!nm_device_get_managed(other) && nm_device_get_managed(device)))))
            selected[slot] = device;
    }
    if (cards[WIFI].device != selected[WIFI] || !radio_on()) {
        if (pending || network) close_editor();
    }
    for (int i = 0; i < 2; i++) g_set_object(&cards[i].device, selected[i]);
    if (cards[ETHERNET].device) {
        watch(G_OBJECT(cards[ETHERNET].device), "notify::speed");
        watch(G_OBJECT(cards[ETHERNET].device), "notify::carrier");
    }
    if (wifi()) {
        watch(G_OBJECT(wifi()), "notify::access-points");
        watch(G_OBJECT(wifi()), "notify::last-scan");
        watch(G_OBJECT(wifi()), "notify::active-access-point");
        NMAccessPoint *ap = nm_device_wifi_get_active_access_point(wifi());
        if (ap) {
            g_ptr_array_add(watched, g_object_ref(ap));
            watch(G_OBJECT(ap), "notify::strength");
            watch(G_OBJECT(ap), "notify::frequency");
        }
    }
    const GPtrArray *active = nm_client_get_active_connections(client);
    for (guint i = 0; i < active->len; i++) {
        GObject *connection = active->pdata[i];
        g_ptr_array_add(watched, g_object_ref(connection));
        watch(connection, "notify::state");
        watch(connection, "notify::default");
        watch(connection, "notify::default6");
    }
}

static gboolean render(gpointer unused G_GNUC_UNUSED) {
    queued = 0;
    if (!window) return G_SOURCE_REMOVE;
    adapters();
    update_summary();
    update_card(ETHERNET);
    update_card(WIFI);
    gtk_widget_set_visible(scan, page == NEARBY);
    gtk_widget_set_sensitive(scan, wifi() && radio_on());
    gtk_widget_set_visible(columns, page == INTERFACES);
    if (page != INTERFACES) gtk_widget_hide(extras);
    gtk_widget_set_visible(hidden, page == NEARBY && wifi() && radio_on());
    GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(window));
    g_autoptr(GObject) subject = focus ? g_object_get_data(G_OBJECT(focus), "subject") : NULL;
    g_autofree char *title = NULL;
    if (subject) {
        g_object_ref(subject);
        title = g_strdup(gtk_button_get_label(GTK_BUTTON(focus)));
    }
    empty_box(list);
    profiles();
    if (page == NEARBY) nearby();
    if (page == INTERFACES) interfaces();
    gtk_widget_show_all(list);
    if (subject) {
        g_autoptr(GList) lines = gtk_container_get_children(GTK_CONTAINER(list));
        for (GList *it = lines; it; it = it->next) {
            if (!GTK_IS_BOX(it->data)) continue;
            g_autoptr(GList) controls = gtk_container_get_children(it->data);
            for (GList *b = controls; b; b = b->next) {
                if (g_object_get_data(b->data, "subject") == subject &&
                    (NM_IS_DEVICE(subject) || !g_strcmp0(title, gtk_button_get_label(GTK_BUTTON(b->data)))))
                    gtk_widget_grab_focus(b->data);
            }
        }
    }
    return G_SOURCE_REMOVE;
}

static void schedule(void) {
    if (window && !queued) queued = g_idle_add(render, NULL);
}

static void show_page(int index) {
    close_editor();
    page = index;
    for (int i = 0; i < PAGES; i++) {
        GtkStyleContext *css = gtk_widget_get_style_context(tabs[i]);
        if (i == index) gtk_style_context_add_class(css, "selected");
        else gtk_style_context_remove_class(css, "selected");
    }
    gtk_widget_grab_focus(tabs[index]);
    GtkWidget *scroll = gtk_widget_get_ancestor(list, GTK_TYPE_SCROLLED_WINDOW);
    gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scroll)), 0);
    schedule();
}

static void tab_clicked(GtkButton *b G_GNUC_UNUSED, gpointer data) {
    show_page(GPOINTER_TO_INT(data));
}

static gboolean keys(GtkWidget *widget G_GNUC_UNUSED, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    if (editor || (event->state & gtk_accelerator_get_default_mod_mask())) return FALSE;
    guint key = event->keyval;
    if (key >= GDK_KEY_1 && key < GDK_KEY_1 + PAGES) {
        show_page(key - GDK_KEY_1);
        return TRUE;
    }
    if (key == GDK_KEY_Up || key == GDK_KEY_Down) {
        GtkDirectionType direction = key == GDK_KEY_Down ? GTK_DIR_DOWN : GTK_DIR_UP;
        GtkWidget *last = page == INTERFACES ? extras : hidden;
        if (gtk_widget_has_focus(last) && direction == GTK_DIR_DOWN) return TRUE;
        if (!gtk_widget_child_focus(list, direction)) {
            if (direction == GTK_DIR_DOWN && gtk_widget_get_visible(last)) gtk_widget_grab_focus(last);
            else if (direction == GTK_DIR_UP) gtk_widget_grab_focus(tabs[page]);
        }
        return TRUE;
    }
    return FALSE;
}

void network_page(GtkWidget *panel) {
    client = nm_client_new(NULL, NULL);
    if (!client || !nm_client_get_nm_running(client)) { page_status(NETWORK_PAGE, "NetworkManager unavailable"); return; }
    watched = g_ptr_array_new_with_free_func(unwatch);
    gtk_widget_set_name(panel, "network");
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(panel));
    GtkWidget *title = g_object_ref(children->data);
    gtk_container_remove(GTK_CONTAINER(panel), title);
    GtkWidget *header = row(panel);
    gtk_container_add(GTK_CONTAINER(header), title);
    g_object_unref(title);
    summary = caption(header, "");
    gtk_label_set_xalign(GTK_LABEL(summary), 1);
    style(summary, "net-status");
    GtkWidget *top = row(panel);
    gtk_box_set_homogeneous(GTK_BOX(top), TRUE);
    gtk_box_set_spacing(GTK_BOX(top), 16);
    build_card(top, ETHERNET);
    build_card(top, WIFI);
    g_object_bind_property(toggle, "sensitive", overview_controls.wifi, "sensitive", G_BINDING_SYNC_CREATE);
    g_signal_connect(overview_controls.wifi, "state-set", G_CALLBACK(set_wifi), NULL);

    GtkWidget *bar = row(panel);
    style(bar, "mixer-tabs");
    const char *names[] = {"Nearby", "Saved", "Interfaces"};
    for (int i = 0; i < PAGES; i++)
        tabs[i] = button(bar, names[i], G_CALLBACK(tab_clicked), GINT_TO_POINTER(i));
    caption(bar, "");
    scan = button(bar, "  Scan", G_CALLBACK(refresh), NULL);
    style(scan, "net-scan");
    gtk_widget_set_valign(scan, GTK_ALIGN_CENTER);
    stack = gtk_stack_new();
    gtk_box_pack_start(GTK_BOX(panel), stack, TRUE, TRUE, 0);
    browser = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_stack_add_named(GTK_STACK(stack), browser, "browser");
    columns = interface_row(browser, NULL);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(scroll, -1, 156);
    gtk_widget_set_size_request(browser, -1, 226);
    gtk_box_pack_start(GTK_BOX(browser), scroll, TRUE, TRUE, 0);
    list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(scroll), list);
    hidden = button(browser, "+  Join hidden network", G_CALLBACK(join_hidden), NULL);
    gtk_widget_set_halign(hidden, GTK_ALIGN_START);
    style(hidden, "net-link");
    extras = gtk_toggle_button_new_with_label("Other interfaces");
    gtk_container_add(GTK_CONTAINER(browser), extras);
    gtk_widget_set_halign(extras, GTK_ALIGN_START);
    style(extras, "net-link");
    g_signal_connect(extras, "toggled", G_CALLBACK(schedule), NULL);
    GtkWidget *footer = row(panel);
    style(footer, "net-footer");
    gtk_widget_set_hexpand(fuji_label(footer, "1–3  Sections     ↑ ↓  Navigate     Enter  Select", "muted"), TRUE);
    fuji_label(footer, "Esc  Close", "muted");
    g_signal_connect(panel, "key-press-event", G_CALLBACK(keys), NULL);
    const char *signals[] = {"notify::devices", "notify::connections", "notify::active-connections",
        "notify::connectivity", "notify::primary-connection", "notify::wireless-enabled",
        "notify::wireless-hardware-enabled", "notify::nm-running"};
    for (guint i = 0; i < G_N_ELEMENTS(signals); i++) watch(G_OBJECT(client), signals[i]);
    gtk_widget_show_all(panel);
    /* Keep the Interfaces-only rows out of the initial Nearby allocation. */
    gtk_widget_set_no_show_all(columns, TRUE);
    gtk_widget_set_no_show_all(extras, TRUE);
    gtk_widget_hide(columns);
    gtk_widget_hide(extras);
    show_page(NEARBY);
}

int network_toggle(void) {
    g_autoptr(GDBusProxy) proxy = g_dbus_proxy_new_for_bus_sync(G_BUS_TYPE_SYSTEM, 0, NULL,
        NM_DBUS_SERVICE, NM_DBUS_PATH, NM_DBUS_INTERFACE, NULL, NULL);
    return toggle_radio(proxy, "WirelessEnabled", WIFI_ON, WIFI_OFF);
}
