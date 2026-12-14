#include "control.h"
#include <NetworkManager.h>

static NMClient *client;
static NMDeviceWifi *wifi;
static GtkWidget *toggle, *scan, *list, *prompt, *password, *network, *state;
static NMAccessPoint *pending;

static void done(GObject *object, GAsyncResult *res, gpointer operation) {
    g_autoptr(GError) error = NULL;
    g_autoptr(NMActiveConnection) connection = NULL;
    const char *op = operation;
    if (g_str_equal(op, "scan"))
        nm_device_wifi_request_scan_finish(NM_DEVICE_WIFI(object), res, &error);
    else if (g_str_equal(op, "disconnect"))
        nm_device_disconnect_finish(NM_DEVICE(object), res, &error);
    else if (g_str_equal(op, "activate"))
        connection = nm_client_activate_connection_finish(client, res, &error);
    else if (g_str_equal(op, "new"))
        connection = nm_client_add_and_activate_connection_finish(client, res, &error);
    else if (nm_client_dbus_set_property_finish(client, res, &error))
        fuji_notify(g_str_equal(op, "on") ? WIFI_ON : WIFI_OFF);
    if (error) status(error->message);
}

static void radio(void) {
    gboolean on = !nm_client_wireless_get_enabled(client);
    nm_client_dbus_set_property(client, NM_DBUS_PATH, NM_DBUS_INTERFACE, "WirelessEnabled",
                                g_variant_new_boolean(on), -1, NULL, done, on ? "on" : "off");
}

static void refresh(void) {
    status("");
    nm_device_wifi_request_scan_async(wifi, NULL, done, "scan");
}

static char *ssid(NMAccessPoint *ap) {
    GBytes *bytes = nm_access_point_get_ssid(ap);
    if (!bytes) return g_strdup("Hidden network");
    return nm_utils_ssid_to_utf8(g_bytes_get_data(bytes, NULL), g_bytes_get_size(bytes));
}

static void cancel(void) {
    gtk_entry_set_text(GTK_ENTRY(password), "");
    gtk_widget_hide(prompt);
    g_clear_object(&pending);
}

static void join(void) {
    if (!pending || !wifi) return;
    const char *secret = gtk_entry_get_text(GTK_ENTRY(password));
    NM80211ApSecurityFlags flags = nm_access_point_get_rsn_flags(pending);
    gboolean sae = (flags & NM_802_11_AP_SEC_KEY_MGMT_SAE) && !(flags & NM_802_11_AP_SEC_KEY_MGMT_PSK);
    if (!*secret || (!sae && !nm_utils_wpa_psk_valid(secret))) {
        status("Enter a valid Wi-Fi password.");
        return;
    }
    g_autoptr(NMConnection) profile = nm_simple_connection_new();
    NMSetting *wireless = nm_setting_wireless_new();
    g_object_set(wireless, "ssid", nm_access_point_get_ssid(pending), NULL);
    nm_connection_add_setting(profile, wireless);
    NMSetting *security = nm_setting_wireless_security_new();
    g_object_set(security, "key-mgmt", sae ? "sae" : "wpa-psk", "psk", secret, NULL);
    nm_connection_add_setting(profile, security);
    nm_client_add_and_activate_connection_async(client, profile, NM_DEVICE(wifi),
        nm_object_get_path(NM_OBJECT(pending)), NULL, done, "new");
    cancel();
    status("");
}

static void choose(GtkButton *b G_GNUC_UNUSED, NMAccessPoint *ap) {
    cancel();
    status("");
    if (ap == nm_device_wifi_get_active_access_point(wifi)) {
        nm_device_disconnect_async(NM_DEVICE(wifi), NULL, done, "disconnect");
        return;
    }
    const char *path = nm_object_get_path(NM_OBJECT(ap));
    const GPtrArray *available = nm_device_get_available_connections(NM_DEVICE(wifi));
    for (guint i = 0; i < available->len; i++) {
        NMConnection *profile = available->pdata[i];
        if (nm_access_point_connection_valid(ap, profile)) {
            nm_client_activate_connection_async(client, profile, NM_DEVICE(wifi), path, NULL, done, "activate");
            return;
        }
    }
    guint flags = nm_access_point_get_rsn_flags(ap) | nm_access_point_get_wpa_flags(ap);
    if (flags & (NM_802_11_AP_SEC_KEY_MGMT_PSK | NM_802_11_AP_SEC_KEY_MGMT_SAE)) {
        pending = g_object_ref(ap);
        g_autofree char *name = ssid(ap);
        gtk_label_set_text(GTK_LABEL(network), name);
        gtk_widget_show(prompt);
        gtk_widget_grab_focus(password);
    } else if (nm_access_point_get_flags(ap) & NM_802_11_AP_FLAGS_PRIVACY) {
        status("This network needs a saved NetworkManager profile.");
    } else {
        nm_client_add_and_activate_connection_async(client, NULL, NM_DEVICE(wifi), path, NULL, done, "new");
    }
}

static void render(void) {
    if (!window) return;
    gboolean enabled = nm_client_wireless_get_enabled(client);
    gtk_button_set_label(GTK_BUTTON(toggle), enabled ? "Turn off" : "Turn on");
    gtk_widget_set_sensitive(scan, wifi && enabled);
    empty_box(list);
    if (!wifi || !enabled) {
        cancel();
        gtk_label_set_text(GTK_LABEL(state), enabled ? "No adapter" : "Wi-Fi off");
        return;
    }
    NMAccessPoint *current = nm_device_wifi_get_active_access_point(wifi);
    NMDeviceState s = nm_device_get_state(NM_DEVICE(wifi));
    gtk_label_set_text(GTK_LABEL(state), s == NM_DEVICE_STATE_ACTIVATED ? "Connected" :
        s == NM_DEVICE_STATE_FAILED ? "Connection failed" :
        s == NM_DEVICE_STATE_DEACTIVATING ? "Disconnecting…" :
        s == NM_DEVICE_STATE_UNAVAILABLE ? "Unavailable" :
        s > NM_DEVICE_STATE_DISCONNECTED ? "Connecting…" : "Disconnected");
    const GPtrArray *aps = nm_device_wifi_get_access_points(wifi);
    g_autoptr(GHashTable) seen = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    for (guint i = 0; i <= aps->len; i++) {
        NMAccessPoint *ap = i ? aps->pdata[i-1] : current;
        if (!ap || !nm_access_point_get_ssid(ap)) continue;
        g_autofree char *name = ssid(ap);
        gboolean secure = nm_access_point_get_flags(ap) & NM_802_11_AP_FLAGS_PRIVACY;
        if (!g_hash_table_add(seen, g_strdup_printf("%d:%s", secure, name))) continue;
        GtkWidget *line = row(list);
        caption(line, name);
        g_autofree char *quality = g_strdup_printf("%s  %u%%", secure ? "" : "Open", nm_access_point_get_strength(ap));
        fuji_label(line, quality, "muted");
        GtkWidget *b = button(line, ap == current ? "Disconnect" : "Connect", G_CALLBACK(choose), ap);
        g_object_set_data_full(G_OBJECT(b), "ap", g_object_ref(ap), g_object_unref);
    }
    if (!g_hash_table_size(seen)) fuji_label(list, "No visible networks. Try Scan.", "muted");
    gtk_widget_show_all(list);
}

static void adapters(void) {
    if (!window) return;
    if (wifi) {
        g_signal_handlers_disconnect_by_func(wifi, render, NULL);
        g_clear_object(&wifi);
        cancel();
    }
    const GPtrArray *devices = nm_client_get_devices(client);
    for (guint i = 0; i < devices->len; i++) {
        if (!NM_IS_DEVICE_WIFI(devices->pdata[i])) continue;
        wifi = g_object_ref(devices->pdata[i]);
        g_signal_connect(wifi, "notify::access-points", G_CALLBACK(render), NULL);
        g_signal_connect(wifi, "notify::last-scan", G_CALLBACK(render), NULL);
        g_signal_connect(wifi, "notify::state", G_CALLBACK(render), NULL);
        g_signal_connect(wifi, "notify::active-access-point", G_CALLBACK(render), NULL);
        break;
    }
    render();
}

static void build(GtkWidget *panel) {
    client = nm_client_new(NULL, NULL);
    if (!client) { status("NetworkManager unavailable"); return; }
    GtkWidget *header = row(panel);
    state = caption(header, "");
    scan = button(header, "Scan", G_CALLBACK(refresh), NULL);
    toggle = button(header, "", G_CALLBACK(radio), NULL);
    prompt = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_add(GTK_CONTAINER(panel), prompt);
    network = caption(prompt, "");
    GtkWidget *line = row(prompt);
    password = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(password), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(password), "Password");
    g_signal_connect(password, "activate", G_CALLBACK(join), NULL);
    gtk_box_pack_start(GTK_BOX(line), password, TRUE, TRUE, 0);
    button(line, "Join", G_CALLBACK(join), NULL);
    button(line, "Cancel", G_CALLBACK(cancel), NULL);
    gtk_widget_show_all(prompt);
    gtk_widget_hide(prompt);
    gtk_widget_set_no_show_all(prompt, TRUE);
    list = device_list(panel);
    g_signal_connect(client, "notify::wireless-enabled", G_CALLBACK(render), NULL);
    g_signal_connect(client, "notify::devices", G_CALLBACK(adapters), NULL);
    adapters();
}

int main(int argc, char **argv) {
    if (argc == 2 && g_str_equal(argv[1], "toggle")) {
        g_autoptr(GDBusProxy) proxy = g_dbus_proxy_new_for_bus_sync(G_BUS_TYPE_SYSTEM, 0, NULL,
            NM_DBUS_SERVICE, NM_DBUS_PATH, NM_DBUS_INTERFACE, NULL, NULL);
        return toggle_radio(proxy, "WirelessEnabled", WIFI_ON, WIFI_OFF);
    }
    return control("Wifi", "Wi-Fi", build);
}
