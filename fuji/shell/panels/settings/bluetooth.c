#include "settings.h"

#define ADAPTER "org.bluez.Adapter1"
#define DEVICE "org.bluez.Device1"
#define AGENT "/local/fuji/Bluetooth/Agent"

static GDBusObjectManager *manager;
static GDBusProxy *adapter;
static GtkWidget *list, *pages, *offline, *toggle, *scan, *prompt, *question;
static GDBusMethodInvocation *request;
static gboolean discovering, scanning_pending, power_pending, powered, syncing;
static guint session;

static void style(GtkWidget *widget, const char *name) {
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), name);
}

static void render(void);
static void discover(void);

static gboolean flag(GDBusProxy *proxy, const char *key) {
    g_autoptr(GVariant) value = g_dbus_proxy_get_cached_property(proxy, key);
    return value && g_variant_get_boolean(value);
}

static void power_done(GObject *object, GAsyncResult *result, gpointer data) {
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_proxy_call_finish(G_DBUS_PROXY(object), result, &error);
    if (!window) return;
    power_pending = FALSE;
    render();
    if (object != G_OBJECT(adapter)) return;
    if (error) page_status(BLUETOOTH_PAGE, error->message);
    else fuji_notify(GPOINTER_TO_INT(data));
}

static void power(GtkSwitch *widget) {
    if (syncing || !adapter || power_pending) return;
    gboolean on = gtk_switch_get_active(widget);
    if (on == powered) return;
    page_status(BLUETOOTH_PAGE, "");
    power_pending = TRUE;
    gtk_widget_set_sensitive(toggle, FALSE);
    gtk_widget_set_sensitive(pages, FALSE);
    gtk_widget_set_sensitive(scan, FALSE);
    g_dbus_proxy_call(adapter, "org.freedesktop.DBus.Properties.Set",
        g_variant_new("(ssv)", ADAPTER, "Powered", g_variant_new_boolean(on)),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, power_done, GINT_TO_POINTER(on ? BLUETOOTH_ON : BLUETOOTH_OFF));
}

static void discovery_done(GObject *object, GAsyncResult *result, gpointer data) {
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_proxy_call_finish(G_DBUS_PROXY(object), result, &error);
    if (!window || object != G_OBJECT(adapter) || GPOINTER_TO_UINT(data) != session) return;
    scanning_pending = FALSE;
    if (!error) discovering = !discovering;
    else if (!power_pending) page_status(BLUETOOTH_PAGE, error->message);
    if (!error && discovering && !gtk_widget_get_visible(window)) discover();
    render();
}

static void discover(void) {
    page_status(BLUETOOTH_PAGE, "");
    scanning_pending = TRUE;
    gtk_widget_set_sensitive(scan, FALSE);
    g_dbus_proxy_call(adapter, discovering ? "StopDiscovery" : "StartDiscovery", NULL,
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, discovery_done, GUINT_TO_POINTER(session));
}

static void operation_done(GObject *object, GAsyncResult *result, gpointer data) {
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_proxy_call_finish(G_DBUS_PROXY(object), result, &error);
    /* BlueZ can report a locally aborted connection after a full off/on cycle. */
    if (!window || !powered || power_pending || GPOINTER_TO_UINT(data) != session) return;
    if (error) {
        g_dbus_error_strip_remote_error(error);
        page_status(BLUETOOTH_PAGE, error->message);
    }
}

static void operate(GtkButton *button, gpointer method) {
    GDBusProxy *device = g_object_get_data(G_OBJECT(button), "device");
    page_status(BLUETOOTH_PAGE, "");
    if (g_str_equal(method, "RemoveDevice")) {
        g_dbus_proxy_call(adapter, method, g_variant_new("(o)", g_dbus_proxy_get_object_path(device)),
                          G_DBUS_CALL_FLAGS_NONE, -1, NULL, operation_done, GUINT_TO_POINTER(session));
    } else {
        g_dbus_proxy_call(device, method, NULL, G_DBUS_CALL_FLAGS_NONE, 90000, NULL, operation_done, GUINT_TO_POINTER(session));
    }
}

static GtkWidget *command(GtkWidget *line, GDBusProxy *device, char *method, const char *title) {
    GtkWidget *b = button(line, title, G_CALLBACK(operate), method);
    g_object_set_data_full(G_OBJECT(b), "device", g_object_ref(device), g_object_unref);
    return b;
}

static void find_adapter(GList *objects) {
    g_clear_object(&adapter);
    for (GList *it = objects; it && !adapter; it = it->next)
        adapter = (GDBusProxy *)g_dbus_object_get_interface(it->data, ADAPTER);
}

static void device_row(GDBusProxy *device, const char *name, gboolean connected, gboolean paired) {
    GtkWidget *line = row(list);
    style(line, "bt-row");
    g_autoptr(GVariant) icon = g_dbus_proxy_get_cached_property(device, "Icon");
    g_autofree char *symbol = icon ? g_strconcat(g_variant_get_string(icon, NULL), "-symbolic", NULL) : NULL;
    const char *icon_name = symbol && gtk_icon_theme_has_icon(gtk_icon_theme_get_default(), symbol)
        ? symbol : "bluetooth-symbolic";
    GtkWidget *image = gtk_image_new_from_icon_name(icon_name, GTK_ICON_SIZE_LARGE_TOOLBAR);
    gtk_image_set_pixel_size(GTK_IMAGE(image), 18);
    gtk_widget_set_size_request(image, 32, -1);
    gtk_container_add(GTK_CONTAINER(line), image);
    GtkWidget *title = caption(line, name);
    style(title, "bt-name");
    gtk_widget_set_tooltip_text(title, name);
    if (connected || paired) {
        GtkWidget *state = fuji_label(line, connected ? "Connected" : "Paired", connected ? "bt-on" : "muted");
        gtk_widget_set_size_request(state, 96, -1);
    }
    char *method = connected ? "Disconnect" : paired ? "Connect" : "Pair";
    gtk_widget_set_size_request(command(line, device, method, method), 110, -1);
    if (paired) style(command(line, device, "RemoveDevice", "Forget"), "bt-forget");
}

static void section(const char *title, guint count) {
    g_autofree char *text = g_strdup_printf("%s  %u", title, count);
    fuji_label(list, text, "bt-section");
}

static void display(GList *objects) {
    gboolean on = adapter && flag(adapter, "Powered");
    if (powered != on) {
        powered = on;
        session++;
        discovering = scanning_pending = FALSE;
        page_status(BLUETOOTH_PAGE, "");
    }
    if (!power_pending) {
        syncing = TRUE;
        gtk_switch_set_active(GTK_SWITCH(toggle), on);
        syncing = FALSE;
    }
    gtk_widget_set_sensitive(toggle, adapter && !power_pending);
    gtk_widget_set_sensitive(pages, !power_pending);
    gtk_button_set_label(GTK_BUTTON(scan), discovering ? "■  Stop scan" : "  Scan");
    gtk_widget_set_sensitive(scan, on && !scanning_pending && !power_pending);
    GtkStyleContext *css = gtk_widget_get_style_context(scan);
    if (discovering) gtk_style_context_add_class(css, "active");
    else gtk_style_context_remove_class(css, "active");
    empty_box(list);
    gtk_stack_set_visible_child_name(GTK_STACK(pages), on ? "devices" : "offline");
    if (!on) {
        gtk_label_set_text(GTK_LABEL(overview_controls.devices), adapter ? "Off" : "No adapter");
        gtk_label_set_text(GTK_LABEL(offline), adapter ? "Bluetooth is off" : "No Bluetooth adapter found");
        return;
    }
    g_autoptr(GPtrArray) devices = g_ptr_array_new_with_free_func(g_object_unref);
    guint connected = 0, known = 0;
    for (GList *it = objects; it; it = it->next) {
        g_autoptr(GDBusProxy) device = (GDBusProxy *)g_dbus_object_get_interface(it->data, DEVICE);
        if (!device) continue;
        g_autoptr(GVariant) parent = g_dbus_proxy_get_cached_property(device, "Adapter");
        if (!parent || !g_str_equal(g_variant_get_string(parent, NULL), g_dbus_proxy_get_object_path(adapter))) continue;
        g_autoptr(GVariant) name = g_dbus_proxy_get_cached_property(device, "Alias");
        if (!name) continue;
        gboolean active = flag(device, "Connected");
        gboolean saved = active || flag(device, "Paired");
        int position = active ? (int)connected : saved ? (int)known : -1;
        g_ptr_array_insert(devices, position, g_steal_pointer(&device));
        if (active) connected++;
        if (saved) known++;
    }
    g_autofree char *count = g_strdup_printf("%u connected", connected);
    g_autoptr(GVariant) alias = connected == 1 ? g_dbus_proxy_get_cached_property(devices->pdata[0], "Alias") : NULL;
    gtk_label_set_text(GTK_LABEL(overview_controls.devices), alias ? g_variant_get_string(alias, NULL) : count);
    if (known) section("My devices", known);
    for (guint i = 0; i < devices->len; i++) {
        if (i == known) section("Nearby", devices->len - known);
        GDBusProxy *device = devices->pdata[i];
        g_autoptr(GVariant) name = g_dbus_proxy_get_cached_property(device, "Alias");
        device_row(device, g_variant_get_string(name, NULL), i < connected, flag(device, "Paired"));
    }
    if (known == devices->len) {
        section("Nearby", 0);
        fuji_label(list, discovering ? "Looking for nearby devices…" : "Scan to find nearby devices.", "bt-empty");
    }
    gtk_widget_show_all(list);
}

static void render(void) {
    if (!window || !gtk_widget_get_visible(window)) return;
    g_autolist(GDBusObject) objects = g_dbus_object_manager_get_objects(manager);
    find_adapter(objects);
    display(objects);
}

static void changed(GDBusObjectManagerClient *m G_GNUC_UNUSED, GDBusObjectProxy *o G_GNUC_UNUSED,
                    GDBusProxy *proxy G_GNUC_UNUSED, GVariant *changes, char **invalidated,
                    gpointer data G_GNUC_UNUSED) {
    const char *keys[] = {"Powered", "Paired", "Connected", "Alias", "Icon"};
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
    if (!window || !gtk_widget_get_visible(window) || g_strcmp0(owner, sender)) {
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
            page_status(BLUETOOTH_PAGE, text);
        }
        g_dbus_method_invocation_return_value(invocation, NULL);
    }
}

static void pause_bluetooth(void) {
    answer(NULL, NULL);
    if (adapter && discovering && !scanning_pending) discover();
}

static void init_manager(void) {
    manager = g_dbus_object_manager_client_new_for_bus_sync(G_BUS_TYPE_SYSTEM, 0, "org.bluez", "/",
                                                            NULL, NULL, NULL, NULL, NULL);
}

void bluetooth_page(GtkWidget *panel) {
    init_manager();
    if (!manager) { page_status(BLUETOOTH_PAGE, "Bluetooth service unavailable"); return; }
    gtk_widget_set_name(panel, "bluetooth");
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(panel));
    GtkWidget *title = g_object_ref(children->data);
    gtk_container_remove(GTK_CONTAINER(panel), title);
    GtkWidget *header = row(panel);
    gtk_box_pack_start(GTK_BOX(header), title, TRUE, TRUE, 0);
    g_object_unref(title);
    scan = button(header, "Scan", G_CALLBACK(discover), NULL);
    toggle = gtk_switch_new();
    gtk_container_add(GTK_CONTAINER(header), toggle);
    gtk_widget_set_tooltip_text(toggle, "Toggle Bluetooth");
    g_signal_connect(toggle, "notify::active", G_CALLBACK(power), NULL);
    g_object_bind_property(toggle, "active", overview_controls.radio, "active", G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
    g_object_bind_property(toggle, "sensitive", overview_controls.radio, "sensitive", G_BINDING_SYNC_CREATE);
    gtk_widget_set_valign(scan, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(toggle, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request(scan, 114, -1);
    prompt = row(panel);
    style(prompt, "bt-card");
    question = caption(prompt, "");
    style(question, "bt-name");
    style(button(prompt, "Confirm", G_CALLBACK(answer), GINT_TO_POINTER(1)), "active");
    button(prompt, "Decline", G_CALLBACK(answer), NULL);
    gtk_widget_show_all(prompt);
    gtk_widget_hide(prompt);
    gtk_widget_set_no_show_all(prompt, TRUE);
    pages = gtk_stack_new();
    gtk_container_add(GTK_CONTAINER(panel), pages);
    GtkWidget *devices = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_stack_add_named(GTK_STACK(pages), devices, "devices");
    list = device_list(devices);
    gtk_box_set_spacing(GTK_BOX(list), 0);
    GtkWidget *scroll = gtk_widget_get_ancestor(list, GTK_TYPE_SCROLLED_WINDOW);
    gtk_widget_set_size_request(scroll, -1, 410);
    GtkWidget *empty = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_valign(empty, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(empty, GTK_ALIGN_CENTER);
    style(empty, "bt-offline");
    gtk_stack_add_named(GTK_STACK(pages), empty, "offline");
    GtkWidget *icon = gtk_image_new_from_icon_name("bluetooth-disabled-symbolic", GTK_ICON_SIZE_DIALOG);
    gtk_image_set_pixel_size(GTK_IMAGE(icon), 56);
    gtk_container_add(GTK_CONTAINER(empty), icon);
    offline = fuji_label(empty, "", NULL);
    gtk_label_set_xalign(GTK_LABEL(offline), .5);
    gtk_widget_show_all(pages);
    g_signal_connect_after(window, "show", G_CALLBACK(render), NULL);
    g_signal_connect(window, "hide", G_CALLBACK(pause_bluetooth), NULL);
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

int bluetooth_toggle(void) {
    init_manager();
    if (!manager) return 1;
    g_autolist(GDBusObject) objects = g_dbus_object_manager_get_objects(manager);
    find_adapter(objects);
    return toggle_radio(adapter, "Powered", BLUETOOTH_ON, BLUETOOTH_OFF);
}
