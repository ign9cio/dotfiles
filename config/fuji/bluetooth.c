#include "control.h"

#define ADAPTER "org.bluez.Adapter1"
#define DEVICE "org.bluez.Device1"
#define AGENT "/local/fuji/Bluetooth/Agent"

static GDBusObjectManager *manager;
static GDBusProxy *adapter;
static GtkWidget *list, *toggle, *scan, *label, *prompt, *question;
static GDBusMethodInvocation *request;
static gboolean discovering;

static gboolean flag(GDBusProxy *proxy, const char *key) {
    g_autoptr(GVariant) value = g_dbus_proxy_get_cached_property(proxy, key);
    return value && g_variant_get_boolean(value);
}

static void power(void) {
    gboolean on = !flag(adapter, "Powered");
    g_dbus_proxy_call(adapter, "org.freedesktop.DBus.Properties.Set",
        g_variant_new("(ssv)", ADAPTER, "Powered", g_variant_new_boolean(on)),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, completed, GINT_TO_POINTER(on ? BLUETOOTH_ON : BLUETOOTH_OFF));
}

static void discovery_done(GObject *object, GAsyncResult *result, gpointer data) {
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_proxy_call_finish(G_DBUS_PROXY(object), result, &error);
    if (!window || object != G_OBJECT(adapter)) return;
    if (error) status(error->message);
    else discovering = GPOINTER_TO_INT(data);
    gtk_button_set_label(GTK_BUTTON(scan), discovering ? "Stop scan" : "Scan");
    gtk_widget_set_sensitive(scan, flag(adapter, "Powered"));
}

static void discover(void) {
    status("");
    gtk_widget_set_sensitive(scan, FALSE);
    g_dbus_proxy_call(adapter, discovering ? "StopDiscovery" : "StartDiscovery", NULL,
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, discovery_done, GINT_TO_POINTER(!discovering));
}

static void operate(GtkButton *button, gpointer method) {
    GDBusProxy *device = g_object_get_data(G_OBJECT(button), "device");
    status("");
    if (g_str_equal(method, "RemoveDevice")) {
        g_dbus_proxy_call(adapter, method, g_variant_new("(o)", g_dbus_proxy_get_object_path(device)),
                          G_DBUS_CALL_FLAGS_NONE, -1, NULL, completed, NULL);
    } else {
        g_dbus_proxy_call(device, method, NULL, G_DBUS_CALL_FLAGS_NONE, 90000, NULL, completed, NULL);
    }
}

static void command(GtkWidget *line, GDBusProxy *device, char *method, const char *title) {
    GtkWidget *b = button(line, title, G_CALLBACK(operate), method);
    g_object_set_data_full(G_OBJECT(b), "device", g_object_ref(device), g_object_unref);
}

static void find_adapter(GList *objects) {
    g_clear_object(&adapter);
    for (GList *it = objects; it && !adapter; it = it->next)
        adapter = (GDBusProxy *)g_dbus_object_get_interface(it->data, ADAPTER);
}

static void render(void) {
    if (!window) return;
    g_autolist(GDBusObject) objects = g_dbus_object_manager_get_objects(manager);
    find_adapter(objects);
    gboolean on = adapter && flag(adapter, "Powered");
    if (!on) discovering = FALSE;
    gtk_button_set_label(GTK_BUTTON(scan), discovering ? "Stop scan" : "Scan");
    gtk_widget_set_sensitive(scan, on);
    gtk_widget_set_sensitive(toggle, adapter != NULL);
    gtk_button_set_label(GTK_BUTTON(toggle), on ? "Turn off" : "Turn on");
    gtk_label_set_text(GTK_LABEL(label), !adapter ? "No adapter" : on ? "Bluetooth on" : "Bluetooth off");
    empty_box(list);
    if (!on) return;
    int count = 0;
    for (GList *it = objects; it; it = it->next) {
        g_autoptr(GDBusProxy) device = (GDBusProxy *)g_dbus_object_get_interface(it->data, DEVICE);
        if (!device) continue;
        g_autoptr(GVariant) parent = g_dbus_proxy_get_cached_property(device, "Adapter");
        if (!parent || !g_str_equal(g_variant_get_string(parent, NULL), g_dbus_proxy_get_object_path(adapter))) continue;
        gboolean paired = flag(device, "Paired"), connected = flag(device, "Connected");
        g_autoptr(GVariant) name = g_dbus_proxy_get_cached_property(device, "Alias");
        if (!name) continue;
        GtkWidget *line = row(list);
        caption(line, g_variant_get_string(name, NULL));
        if (connected) command(line, device, "Disconnect", "Disconnect");
        else if (paired) command(line, device, "Connect", "Connect");
        else command(line, device, "Pair", "Pair");
        if (paired) command(line, device, "RemoveDevice", "Forget");
        if (connected || paired) gtk_box_reorder_child(GTK_BOX(list), line, 0);
        count++;
    }
    if (!count) fuji_label(list, "Scan to find nearby devices.", "muted");
    gtk_widget_show_all(list);
}

static void changed(GDBusObjectManagerClient *m G_GNUC_UNUSED, GDBusObjectProxy *o G_GNUC_UNUSED,
                    GDBusProxy *proxy G_GNUC_UNUSED, GVariant *changes, char **invalidated,
                    gpointer data G_GNUC_UNUSED) {
    const char *keys[] = {"Powered", "Paired", "Connected", "Alias"};
    for (guint i = 0; i < G_N_ELEMENTS(keys); i++) {
        g_autoptr(GVariant) value = g_variant_lookup_value(changes, keys[i], NULL);
        if (value || g_strv_contains((const char *const *)invalidated, keys[i])) {
            render();
            break;
        }
    }
}

static void answer(GtkButton *b G_GNUC_UNUSED, gpointer yes) {
    if (request) {
        if (yes) g_dbus_method_invocation_return_value(request, NULL);
        else g_dbus_method_invocation_return_dbus_error(request, "org.bluez.Error.Rejected", "Declined");
        request = NULL;
    }
    gtk_widget_hide(prompt);
}

/* Only handle pairings initiated by this client. Never take the default agent. */
static void agent(GDBusConnection *bus G_GNUC_UNUSED, const char *sender, const char *path G_GNUC_UNUSED,
                  const char *iface G_GNUC_UNUSED, const char *method, GVariant *args,
                  GDBusMethodInvocation *invocation, gpointer data G_GNUC_UNUSED) {
    g_autofree char *owner = g_dbus_object_manager_client_get_name_owner(G_DBUS_OBJECT_MANAGER_CLIENT(manager));
    if (!window || g_strcmp0(owner, sender)) {
        g_dbus_method_invocation_return_dbus_error(invocation, "org.bluez.Error.Rejected", "Unavailable");
        return;
    }
    answer(NULL, NULL);
    if (g_str_has_prefix(method, "Request") || g_str_equal(method, "AuthorizeService")) {
        guint32 code = 0;
        const char *device;
        g_variant_get_child(args, 0, "&o", &device);
        g_autoptr(GDBusProxy) proxy = (GDBusProxy *)g_dbus_object_manager_get_interface(manager, device, DEVICE);
        g_autoptr(GVariant) alias = proxy ? g_dbus_proxy_get_cached_property(proxy, "Alias") : NULL;
        const char *name = alias ? g_variant_get_string(alias, NULL) : device;
        gboolean numeric = g_str_equal(method, "RequestConfirmation");
        if (numeric) g_variant_get_child(args, 1, "u", &code);
        g_autofree char *text = numeric ? g_strdup_printf("%06u  ·  %s", code, name) :
            g_strdup_printf("%s  ·  %s", g_str_equal(method, "AuthorizeService") ? "Allow service?" : "Pair?", name);
        gtk_label_set_text(GTK_LABEL(question), text);
        request = invocation;
        gtk_widget_show(prompt);
    } else {
        if (g_str_equal(method, "DisplayPasskey")) {
            guint32 code;
            g_variant_get_child(args, 1, "u", &code);
            g_autofree char *text = g_strdup_printf("Enter %06u on the device", code);
            status(text);
        }
        g_dbus_method_invocation_return_value(invocation, NULL);
    }
}

static void init_manager(void) {
    manager = g_dbus_object_manager_client_new_for_bus_sync(G_BUS_TYPE_SYSTEM, 0, "org.bluez", "/",
                                                            NULL, NULL, NULL, NULL, NULL);
}

static void build(GtkWidget *panel) {
    init_manager();
    if (!manager) { status("Bluetooth service unavailable"); return; }
    GtkWidget *header = row(panel);
    label = caption(header, "");
    scan = button(header, "Scan", G_CALLBACK(discover), NULL);
    toggle = button(header, "", G_CALLBACK(power), NULL);
    prompt = row(panel);
    question = caption(prompt, "");
    button(prompt, "Confirm", G_CALLBACK(answer), GINT_TO_POINTER(1));
    button(prompt, "Decline", G_CALLBACK(answer), NULL);
    gtk_widget_show_all(prompt);
    gtk_widget_hide(prompt);
    gtk_widget_set_no_show_all(prompt, TRUE);
    list = device_list(panel);
    g_signal_connect(manager, "object-added", G_CALLBACK(render), NULL);
    g_signal_connect(manager, "object-removed", G_CALLBACK(render), NULL);
    g_signal_connect(manager, "interface-proxy-properties-changed", G_CALLBACK(changed), NULL);
    g_autoptr(GDBusNodeInfo) node = g_dbus_node_info_new_for_xml(
        "<node><interface name='org.bluez.Agent1'>"
        "<method name='Release'/><method name='Cancel'/>"
        "<method name='RequestAuthorization'><arg type='o'/></method>"
        "<method name='AuthorizeService'><arg type='o'/><arg type='s'/></method>"
        "<method name='RequestConfirmation'><arg type='o'/><arg type='u'/></method>"
        "<method name='DisplayPasskey'><arg type='o'/><arg type='u'/><arg type='q'/></method>"
        "</interface></node>", NULL);
    static const GDBusInterfaceVTable vtable = {.method_call = agent};
    GDBusConnection *bus = g_dbus_object_manager_client_get_connection(G_DBUS_OBJECT_MANAGER_CLIENT(manager));
    if (g_dbus_connection_register_object(bus, AGENT, node->interfaces[0], &vtable, NULL, NULL, NULL))
        g_dbus_connection_call(bus, "org.bluez", "/org/bluez", "org.bluez.AgentManager1", "RegisterAgent",
            g_variant_new("(os)", AGENT, "DisplayYesNo"), NULL, 0, -1, NULL, NULL, NULL);
    render();
}

int main(int argc, char **argv) {
    if (argc == 2 && g_str_equal(argv[1], "toggle")) {
        init_manager();
        if (!manager) return 1;
        g_autolist(GDBusObject) objects = g_dbus_object_manager_get_objects(manager);
        find_adapter(objects);
        return toggle_radio(adapter, "Powered", BLUETOOTH_ON, BLUETOOTH_OFF);
    }
    return control("Bluetooth", "Bluetooth", build);
}
