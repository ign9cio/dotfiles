#include "bar.h"
#include <gio/gunixsocketaddress.h>
#include <json-glib/json-glib.h>

static GSocketAddress *control;
static gboolean pending, dirty;
static guint refresh_id;
static char *urgent_address;
static int urgent;

static char *request(const char *command) {
    g_autoptr(GSocketClient) client = g_socket_client_new();
    g_socket_client_set_timeout(client, 2);
    g_autoptr(GSocketConnection) conn = g_socket_client_connect(client, G_SOCKET_CONNECTABLE(control), NULL, NULL);
    if (!conn) return NULL;
    GOutputStream *out = g_io_stream_get_output_stream(G_IO_STREAM(conn));
    if (!g_output_stream_write_all(out, command, strlen(command), NULL, NULL, NULL)) return NULL;
    GInputStream *in = g_io_stream_get_input_stream(G_IO_STREAM(conn));
    g_autoptr(GString) response = g_string_new(NULL);
    char buf[4096];
    gssize n;
    while ((n = g_input_stream_read(in, buf, sizeof buf, NULL, NULL)) > 0)
        g_string_append_len(response, buf, n);
    return n < 0 ? NULL : g_string_free(g_steal_pointer(&response), FALSE);
}

static void dispatch(GTask *task, gpointer source G_GNUC_UNUSED, gpointer data, GCancellable *cancel G_GNUC_UNUSED) {
    g_autofree char *reply = request(data);
    if (!reply || !g_str_has_prefix(reply, "ok")) g_warning("Workspace switch failed: %s", reply ? reply : "no reply");
    g_task_return_boolean(task, reply != NULL);
}

static void focus(const char *target) {
    /* Only numeric ids and the two fixed relative selectors reach the dispatcher. */
    char *cmd = g_strdup_printf("/dispatch hl.dsp.focus({ workspace = %s })", target);
    g_autoptr(GTask) task = g_task_new(NULL, NULL, NULL, NULL);
    g_task_set_task_data(task, cmd, g_free);
    g_task_run_in_thread(task, dispatch);
}

static void clicked(GtkButton *button) {
    g_autofree char *id = g_strdup_printf("%d", GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button), "id")));
    focus(id);
}

static gboolean scroll(GtkWidget *button G_GNUC_UNUSED, GdkEventScroll *event) {
    static double total;
    if (event->direction == GDK_SCROLL_SMOOTH) {
        if (event->is_stop) { total = 0; return TRUE; }
        total += event->delta_y;
    } else total = event->direction == GDK_SCROLL_UP ? -1 : 1;
    if (total >= 1 || total <= -1) {
        focus(total < 0 ? "\"e+1\"" : "\"e-1\"");
        total = 0;
    }
    return TRUE;
}

static int active_workspace(Bar *bar, JsonArray *outputs) {
    GdkRectangle rect;
    gdk_monitor_get_geometry(bar->monitor, &rect);
    for (guint i = 0; i < json_array_get_length(outputs); i++) {
        JsonObject *output = json_array_get_object_element(outputs, i);
        if (json_object_get_int_member(output, "x") == rect.x && json_object_get_int_member(output, "y") == rect.y)
            return json_object_get_int_member(json_object_get_object_member(output, "activeWorkspace"), "id");
    }
    return 0;
}

static gint compare_id(gconstpointer a, gconstpointer b) {
    return GPOINTER_TO_INT(a) - GPOINTER_TO_INT(b);
}

static void show_workspaces(JsonArray *spaces, JsonArray *outputs) {
    g_autoptr(GHashTable) by_id = g_hash_table_new(g_direct_hash, g_direct_equal);
    for (int i = 1; i <= 5; i++) g_hash_table_insert(by_id, GINT_TO_POINTER(i), NULL);
    for (guint i = 0; i < json_array_get_length(spaces); i++) {
        JsonObject *space = json_array_get_object_element(spaces, i);
        int id = json_object_get_int_member(space, "id");
        if (id > 0) g_hash_table_insert(by_id, GINT_TO_POINTER(id), space);
    }
    g_autoptr(GList) ids = g_list_sort(g_hash_table_get_keys(by_id), compare_id);
    for (GList *it = bars; it; it = it->next) {
        Bar *bar = it->data;
        int active = active_workspace(bar, outputs);
        if (urgent == active) urgent = 0;
        g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(bar->workspaces));
        GList *cursor = children;
        for (GList *key = ids; key; key = key->next) {
            JsonObject *space = g_hash_table_lookup(by_id, key->data);
            int id = GPOINTER_TO_INT(key->data);
            GtkWidget *button;
            if (cursor) {
                button = cursor->data;
                cursor = cursor->next;
            } else {
                button = gtk_button_new();
                gtk_container_add(GTK_CONTAINER(bar->workspaces), button);
                gtk_widget_add_events(button, GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
                g_signal_connect(button, "clicked", G_CALLBACK(clicked), NULL);
                g_signal_connect(button, "scroll-event", G_CALLBACK(scroll), NULL);
            }
            g_object_set_data(G_OBJECT(button), "id", key->data);
            char number[16];
            g_snprintf(number, sizeof number, "%d", id);
            const char *name = space ? json_object_get_string_member(space, "name") : number;
            if (g_strcmp0(gtk_button_get_label(GTK_BUTTON(button)), name))
                gtk_button_set_label(GTK_BUTTON(button), name);
            bar_class(button, "empty", !space || !json_object_get_int_member(space, "windows"));
            bar_class(button, "active", active == id);
            bar_class(button, "urgent", urgent == id && space);
            gtk_widget_show_all(button);
        }
        for (; cursor; cursor = cursor->next) gtk_widget_destroy(cursor->data);
    }
}

static void snapshot(GTask *task, gpointer source G_GNUC_UNUSED, gpointer data, GCancellable *cancel G_GNUC_UNUSED) {
    g_autofree char *spaces = request("j/workspaces");
    g_autofree char *outputs = request("j/monitors");
    g_autofree char *clients = data ? request("j/clients") : NULL;
    g_autofree char *json = spaces && outputs ? g_strdup_printf("[%s,%s,%s]", spaces, outputs, clients ? clients : "[]") : NULL;
    g_task_return_pointer(task, g_steal_pointer(&json), g_free);
}

static void ready(GObject *source G_GNUC_UNUSED, GAsyncResult *res, gpointer unused G_GNUC_UNUSED) {
    g_autofree char *json = g_task_propagate_pointer(G_TASK(res), NULL);
    g_autoptr(JsonParser) parser = json_parser_new();
    if (json && json_parser_load_from_data(parser, json, -1, NULL)) {
        JsonArray *state = json_node_get_array(json_parser_get_root(parser));
        JsonArray *clients = json_array_get_array_element(state, 2);
        const char *address = g_task_get_task_data(G_TASK(res));
        for (guint i = 0; address && i < json_array_get_length(clients); i++) {
            JsonObject *client = json_array_get_object_element(clients, i);
            if (g_str_has_suffix(json_object_get_string_member(client, "address"), address))
                urgent = json_object_get_int_member(json_object_get_object_member(client, "workspace"), "id");
        }
        show_workspaces(json_array_get_array_element(state, 0), json_array_get_array_element(state, 1));
    }
    pending = FALSE;
    if (dirty) workspaces_refresh();
}

static gboolean refresh(gpointer unused G_GNUC_UNUSED) {
    refresh_id = 0;
    dirty = FALSE;
    pending = TRUE;
    g_autoptr(GTask) task = g_task_new(NULL, NULL, ready, NULL);
    g_task_set_task_data(task, g_steal_pointer(&urgent_address), g_free);
    g_task_run_in_thread(task, snapshot);
    return G_SOURCE_REMOVE;
}

void workspaces_refresh(void) {
    if (pending) dirty = TRUE;
    else if (!refresh_id) refresh_id = g_timeout_add(12, refresh, NULL);
}

static void event(GObject *source, GAsyncResult *res, gpointer data G_GNUC_UNUSED) {
    GDataInputStream *in = G_DATA_INPUT_STREAM(source);
    g_autofree char *line = g_data_input_stream_read_line_finish(in, res, NULL, NULL);
    if (!line) exit(EXIT_FAILURE); /* systemd reconnects after compositor IPC loss */
    const char *types[] = {"workspace", "focusedmon", "monitor", "createworkspace", "destroyworkspace",
                           "moveworkspace", "renameworkspace", "openwindow", "closewindow", "movewindow",
                           "urgent", "configreloaded"};
    if (g_str_has_prefix(line, "urgent>>")) {
        g_free(urgent_address);
        urgent_address = g_strdup(line + strlen("urgent>>"));
    }
    for (guint i = 0; i < G_N_ELEMENTS(types); i++)
        if (g_str_has_prefix(line, types[i])) { workspaces_refresh(); break; }
    g_data_input_stream_read_line_async(in, G_PRIORITY_DEFAULT, NULL, event, NULL);
}

void workspaces_start(void) {
    g_autofree char *dir = g_build_filename(g_get_user_runtime_dir(), "hypr", g_getenv("HYPRLAND_INSTANCE_SIGNATURE"), NULL);
    g_autofree char *path = g_build_filename(dir, ".socket.sock", NULL);
    g_autofree char *path2 = g_build_filename(dir, ".socket2.sock", NULL);
    control = g_unix_socket_address_new(path);
    g_autoptr(GSocketAddress) events = g_unix_socket_address_new(path2);
    g_autoptr(GSocketClient) client = g_socket_client_new();
    GSocketConnection *conn = g_socket_client_connect(client, G_SOCKET_CONNECTABLE(events), NULL, NULL);
    if (!conn) g_error("Cannot connect to Hyprland events at %s", path2);
    GDataInputStream *in = g_data_input_stream_new(g_io_stream_get_input_stream(G_IO_STREAM(conn)));
    g_object_set_data_full(G_OBJECT(in), "connection", conn, g_object_unref);
    g_data_input_stream_read_line_async(in, G_PRIORITY_DEFAULT, NULL, event, NULL);
    g_object_unref(in);
}
