#define POLKIT_AGENT_I_KNOW_API_IS_SUBJECT_TO_CHANGE
#include <polkitagent/polkitagent.h>
#include "ui.h"

typedef PolkitAgentListener Agent;
typedef PolkitAgentListenerClass AgentClass;
G_DEFINE_TYPE(Agent, agent, POLKIT_AGENT_TYPE_LISTENER)

/* Only one conversation can own keyboard focus. The authority supplies the
 * identities, prompt and cookie; authentication stays in Polkit's PAM helper. */
static GtkWidget *window, *message, *identity, *users, *details, *action_name, *prompt, *hint, *submit, *status;
static GTask *request;
static GPtrArray *identities;
static PolkitAgentSession *session;
static char *cookie;
static gulong cancelled;
static guint attempts;

static void clear_session(void) {
    if (!session) return;
    g_signal_handlers_disconnect_by_data(session, window);
    polkit_agent_session_cancel(session);
    g_clear_object(&session);
}

static void finish(gboolean cancel) {
    if (!request) return;
    g_autoptr(GTask) task = g_steal_pointer(&request);
    if (cancelled) g_signal_handler_disconnect(g_task_get_cancellable(task), cancelled);
    cancelled = 0;
    gtk_entry_set_text(GTK_ENTRY(prompt), "");
    gtk_widget_hide(window);
    clear_session();
    g_clear_pointer(&cookie, g_free);
    g_clear_pointer(&identities, g_ptr_array_unref);
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(users));
    if (cancel) g_task_return_new_error(task, POLKIT_ERROR, POLKIT_ERROR_CANCELLED, "Authentication cancelled");
    else g_task_return_boolean(task, TRUE);
}

static void cancel(void) {
    finish(TRUE);
}

static gboolean close_window(void) {
    cancel();
    return TRUE;
}

static void ask(PolkitAgentSession *source G_GNUC_UNUSED, const char *text, gboolean echo) {
    gtk_entry_set_visibility(GTK_ENTRY(prompt), echo);
    gtk_label_set_text(GTK_LABEL(hint), text);
    atk_object_set_name(gtk_widget_get_accessible(prompt), text);
    gtk_widget_set_sensitive(prompt, TRUE);
    gtk_widget_set_sensitive(submit, TRUE);
    gtk_widget_grab_focus(prompt);
}

static void changed(void) {
    gtk_widget_set_visible(hint, !gtk_entry_get_text_length(GTK_ENTRY(prompt)));
}

static void inform(PolkitAgentSession *source G_GNUC_UNUSED, const char *text) {
    gtk_label_set_text(GTK_LABEL(status), text);
}

static void respond(void) {
    if (!session || !gtk_widget_get_sensitive(prompt)) return;
    gtk_widget_set_sensitive(prompt, FALSE);
    gtk_widget_set_sensitive(submit, FALSE);
    gtk_label_set_text(GTK_LABEL(status), "");
    polkit_agent_session_response(session, gtk_entry_get_text(GTK_ENTRY(prompt)));
    gtk_entry_set_text(GTK_ENTRY(prompt), "");
}

static void begin_session(void);

static void completed(PolkitAgentSession *source G_GNUC_UNUSED, gboolean authorized) {
    g_clear_object(&session);
    if (authorized || ++attempts >= 3) {
        finish(FALSE);
        return;
    }
    gtk_label_set_text(GTK_LABEL(status), "Authentication failed. Try again.");
    begin_session();
}

static void begin_session(void) {
    int index = gtk_combo_box_get_active(GTK_COMBO_BOX(users));
    if (!request || index < 0) return;
    clear_session();
    gtk_entry_set_text(GTK_ENTRY(prompt), "");
    gtk_widget_set_sensitive(prompt, FALSE);
    gtk_widget_set_sensitive(submit, FALSE);
    session = polkit_agent_session_new(identities->pdata[index], cookie);
    g_signal_connect(session, "request", G_CALLBACK(ask), window);
    g_signal_connect(session, "show-info", G_CALLBACK(inform), window);
    g_signal_connect(session, "show-error", G_CALLBACK(inform), window);
    g_signal_connect(session, "completed", G_CALLBACK(completed), window);
    polkit_agent_session_initiate(session);
}

static void initiate(PolkitAgentListener *listener, const gchar *action, const gchar *text,
                     const gchar *icon G_GNUC_UNUSED, PolkitDetails *info G_GNUC_UNUSED,
                     const gchar *token, GList *choices, GCancellable *cancellable,
                     GAsyncReadyCallback callback, gpointer data) {
    GTask *task = g_task_new(listener, cancellable, callback, data);
    if (request || !choices || g_cancellable_is_cancelled(cancellable)) {
        g_task_return_new_error(task, POLKIT_ERROR, POLKIT_ERROR_CANCELLED, "Authentication unavailable");
        g_object_unref(task);
        return;
    }
    request = task;
    attempts = 0;
    cookie = g_strdup(token);
    identities = g_ptr_array_new_with_free_func(g_object_unref);
    int preferred = 0;
    for (GList *it = choices; it; it = it->next) {
        PolkitIdentity *id = it->data;
        if (!POLKIT_IS_UNIX_USER(id)) continue;
        if (polkit_unix_user_get_uid(POLKIT_UNIX_USER(id)) == (int)getuid()) preferred = identities->len;
        g_autofree char *name = polkit_identity_to_string(id);
        const char *user = g_str_has_prefix(name, "unix-user:") ? name + 10 : name;
        g_autofree char *label = g_strdup_printf("Authenticate as %s", user);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(users), label);
        gtk_label_set_text(GTK_LABEL(identity), label);
        g_ptr_array_add(identities, g_object_ref(id));
    }
    if (!identities->len) { cancel(); return; }
    if (cancellable) cancelled = g_signal_connect(cancellable, "cancelled", G_CALLBACK(cancel), NULL);
    gtk_widget_set_visible(users, identities->len > 1);
    gtk_widget_set_visible(identity, identities->len == 1);
    gtk_label_set_text(GTK_LABEL(message), text);
    gtk_label_set_text(GTK_LABEL(action_name), action);
    gtk_label_set_text(GTK_LABEL(status), "");
    gtk_expander_set_expanded(GTK_EXPANDER(details), FALSE);
    gtk_window_present(GTK_WINDOW(window));
    gtk_combo_box_set_active(GTK_COMBO_BOX(users), preferred);
}

static gboolean result(PolkitAgentListener *listener G_GNUC_UNUSED, GAsyncResult *res, GError **error) {
    return g_task_propagate_boolean(G_TASK(res), error);
}

static void agent_init(Agent *agent G_GNUC_UNUSED) {}
static void agent_class_init(AgentClass *klass) {
    klass->initiate_authentication = initiate;
    klass->initiate_authentication_finish = result;
}

static void restyle(const FujiTheme *theme) {
    fuji_style(window, theme);
}

static GtkWidget *wrapped(GtkWidget *parent, const char *style) {
    GtkWidget *label = fuji_label(parent, "", style);
    gtk_label_set_max_width_chars(GTK_LABEL(label), 42);
    gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
    gtk_label_set_line_wrap_mode(GTK_LABEL(label), PANGO_WRAP_WORD_CHAR);
    return label;
}

static void build(GtkApplication *app) {
    window = fuji_window(app, "Fuji authentication", "resources/styles/auth.css");
    gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
    GtkWidget *panel = fuji_panel(window, 0);
    fuji_label(panel, "Authentication required", "heading");
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 18);
    gtk_widget_set_name(card, "identity");
    gtk_container_add(GTK_CONTAINER(panel), card);
    fuji_label(card, "󰌆", "glyph");
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_pack_start(GTK_BOX(card), box, TRUE, TRUE, 0);
    message = wrapped(box, "strong");
    identity = wrapped(box, "muted");
    users = gtk_combo_box_text_new();
    gtk_container_add(GTK_CONTAINER(box), users);
    status = wrapped(panel, "feedback");
    prompt = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(prompt), FALSE);
    gtk_entry_set_input_purpose(GTK_ENTRY(prompt), GTK_INPUT_PURPOSE_PASSWORD);
    gtk_entry_set_input_hints(GTK_ENTRY(prompt), GTK_INPUT_HINT_NO_SPELLCHECK);
    gtk_entry_set_icon_from_icon_name(GTK_ENTRY(prompt), GTK_ENTRY_ICON_PRIMARY, "changes-prevent-symbolic");
    GtkWidget *field = gtk_overlay_new();
    gtk_container_add(GTK_CONTAINER(panel), field);
    gtk_container_add(GTK_CONTAINER(field), prompt);
    hint = fuji_label(NULL, "Password", "muted");
    gtk_label_set_xalign(GTK_LABEL(hint), 0);
    gtk_label_set_ellipsize(GTK_LABEL(hint), PANGO_ELLIPSIZE_END);
    gtk_widget_set_margin_start(hint, 48);
    gtk_overlay_add_overlay(GTK_OVERLAY(field), hint);
    gtk_overlay_set_overlay_pass_through(GTK_OVERLAY(field), hint, TRUE);
    g_signal_connect(prompt, "changed", G_CALLBACK(changed), NULL);
    GtkWidget *actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_name(actions, "actions");
    gtk_container_add(GTK_CONTAINER(panel), actions);
    details = gtk_expander_new("Details");
    gtk_box_pack_start(GTK_BOX(actions), details, TRUE, TRUE, 0);
    action_name = wrapped(details, "muted");
    gtk_label_set_max_width_chars(GTK_LABEL(action_name), 23);
    GtkWidget *back = gtk_button_new_with_label("Cancel");
    gtk_container_add(GTK_CONTAINER(actions), back);
    submit = gtk_button_new_with_label("Authenticate");
    gtk_widget_set_name(submit, "submit");
    gtk_container_add(GTK_CONTAINER(actions), submit);
    g_signal_connect(users, "changed", G_CALLBACK(begin_session), NULL);
    g_signal_connect(window, "delete-event", G_CALLBACK(close_window), NULL);
    g_signal_connect(back, "clicked", G_CALLBACK(cancel), NULL);
    g_signal_connect(prompt, "activate", G_CALLBACK(respond), NULL);
    g_signal_connect(submit, "clicked", G_CALLBACK(respond), NULL);
    fuji_watch_theme(G_OBJECT(window), restyle);
    gtk_widget_show_all(panel);
}

int main(int argc, char **argv) {
    g_set_prgname("fuji-auth");
    gtk_init(&argc, &argv);
    g_autoptr(GtkApplication) app = gtk_application_new("local.fuji.Auth", G_APPLICATION_NON_UNIQUE);
    g_autoptr(GError) error = NULL;
    if (!g_application_register(G_APPLICATION(app), NULL, &error)) goto failed;
    build(app);
    /* A systemd user service belongs to the manager, not the graphical login. */
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, &error);
    if (!bus) goto failed;
    GVariant *reply = g_dbus_connection_call_sync(bus, "org.freedesktop.login1",
        "/org/freedesktop/login1/session/auto", "org.freedesktop.DBus.Properties", "Get",
        g_variant_new("(ss)", "org.freedesktop.login1.Session", "Id"), G_VARIANT_TYPE("(v)"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
    g_object_unref(bus);
    if (!reply) goto failed;
    GVariant *id;
    g_variant_get(reply, "(v)", &id);
    PolkitSubject *subject = polkit_unix_session_new(g_variant_get_string(id, NULL));
    g_variant_unref(id);
    g_variant_unref(reply);
    Agent *agent = g_object_new(agent_get_type(), NULL);
    gpointer handle = polkit_agent_listener_register(agent, POLKIT_AGENT_REGISTER_FLAGS_NONE,
                                                     subject, NULL, NULL, &error);
    g_object_unref(subject);
    g_object_unref(agent);
    if (!handle) goto failed;
    gtk_main();
    polkit_agent_listener_unregister(handle);
    return 0;
failed:
    g_printerr("Cannot register authentication agent: %s\n", error->message);
    return 1;
}
