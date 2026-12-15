#include "portal.h"
#include <gtk/gtkunixprint.h>
#include <unistd.h>

typedef struct {
    GtkPrinter *printer;
    GtkPageSetup *page;
    GtkPrintSettings *settings;
    char *app;
    guint token, timeout;
} Plan;

static GList *plans;

static void release(Plan *plan) {
    plans = g_list_remove(plans, plan);
    if (plan->timeout) g_source_remove(plan->timeout);
    g_object_unref(plan->printer);
    g_object_unref(plan->settings);
    g_object_unref(plan->page);
    g_free(plan->app);
    g_free(plan);
}

void clear_print_jobs(void) {
    while (plans) release(plans->data);
}

static gboolean expire(gpointer data) {
    Plan *plan = data;
    plan->timeout = 0;
    release(plan);
    return G_SOURCE_REMOVE;
}

static Plan *lookup(guint token) {
    for (GList *it = plans; it; it = it->next) {
        Plan *plan = it->data;
        if (plan->token == token) return plan;
    }
    return NULL;
}

static void sent(GtkPrintJob *job, gpointer data, const GError *error) {
    GCancellable *cancel = data;
    close(GPOINTER_TO_INT(g_object_get_data(G_OBJECT(cancel), "fd")));
    if (!g_cancellable_is_cancelled(cancel)) {
        Request *r = g_object_get_data(G_OBJECT(cancel), "request");
        finish_request(r, error ? 2 : 0, NULL);
    }
    g_object_unref(job);
}

static gboolean submit(Request *r, Plan *plan) {
    GDBusMessage *message = g_dbus_method_invocation_get_message(r->call);
    GUnixFDList *fds = g_dbus_message_get_unix_fd_list(message);
    int handle;
    const char *title;
    g_variant_get_child(r->args, 3, "&s", &title);
    g_variant_get_child(r->args, 4, "h", &handle);
    if (!fds || handle < 0 || handle >= g_unix_fd_list_get_length(fds)) return FALSE;
    int fd = g_unix_fd_list_get(fds, handle, NULL);
    if (fd < 0) return FALSE;
    GtkPrintJob *job = gtk_print_job_new(title, plan->printer, plan->settings, plan->page);
    if (!gtk_print_job_set_source_fd(job, fd, NULL)) {
        close(fd);
        g_object_unref(job);
        return FALSE;
    }
    r->printing = g_cancellable_new();
    g_object_set_data(G_OBJECT(r->printing), "fd", GINT_TO_POINTER(fd));
    g_object_set_data(G_OBJECT(r->printing), "request", r);
    if (r->window) gtk_widget_hide(r->window);
    gtk_print_job_send(job, sent, g_object_ref(r->printing), g_object_unref);
    return TRUE;
}

static gboolean prepare(Request *r, GVariantBuilder *out) {
    GtkPrintUnixDialog *dialog = GTK_PRINT_UNIX_DIALOG(r->window);
    GtkPrinter *printer = gtk_print_unix_dialog_get_selected_printer(dialog);
    if (!printer) return FALSE;
    Plan *plan = g_new0(Plan, 1);
    plan->printer = g_object_ref(printer);
    plan->page = g_object_ref(gtk_print_unix_dialog_get_page_setup(dialog));
    plan->settings = gtk_print_unix_dialog_get_settings(dialog);
    if (g_str_equal(r->method, "Print")) {
        gboolean ok = submit(r, plan);
        release(plan);
        return ok;
    }
    plan->app = g_strdup(r->app);
    do plan->token = g_random_int(); while (!plan->token || lookup(plan->token));
    plan->timeout = g_timeout_add_seconds(300, expire, plan);
    plans = g_list_prepend(plans, plan);
    g_variant_builder_add(out, "{sv}", "token", g_variant_new_uint32(plan->token));
    g_variant_builder_add(out, "{sv}", "settings", gtk_print_settings_to_gvariant(plan->settings));
    g_variant_builder_add(out, "{sv}", "page-setup", gtk_page_setup_to_gvariant(plan->page));
    return TRUE;
}

gboolean print_dialog(Request *r, const char *title) {
    guint token;
    gboolean setup = g_str_equal(r->method, "PreparePrint");
    if (!setup && g_variant_lookup(r->options, "token", "u", &token) && token) {
        Plan *plan = lookup(token);
        gboolean ok = FALSE;
        if (plan && !g_strcmp0(plan->app, r->app)) {
            ok = submit(r, plan);
            release(plan);
        }
        if (!ok) finish_request(r, 2, NULL);
        return FALSE;
    }
    r->window = gtk_print_unix_dialog_new(title, NULL);
    gtk_widget_set_name(r->window, "printer");
    r->accept = prepare;
    GtkPrintUnixDialog *dialog = GTK_PRINT_UNIX_DIALOG(r->window);
    gtk_print_unix_dialog_set_embed_page_setup(dialog, TRUE);
    gtk_print_unix_dialog_set_support_selection(dialog, TRUE);
    gtk_print_unix_dialog_set_has_selection(dialog, flag(r, "has_selected_pages", FALSE));
    if (flag(r, "has_current_page", FALSE)) gtk_print_unix_dialog_set_current_page(dialog, 0);
    GtkPrintCapabilities caps = GTK_PRINT_CAPABILITY_PAGE_SET | GTK_PRINT_CAPABILITY_COPIES |
        GTK_PRINT_CAPABILITY_COLLATE | GTK_PRINT_CAPABILITY_REVERSE | GTK_PRINT_CAPABILITY_SCALE;
    g_auto(GStrv) formats = NULL;
    g_variant_lookup(r->options, "supported_output_file_formats", "^as", &formats);
    if (!formats || g_strv_contains((const char *const *)formats, "pdf")) caps |= GTK_PRINT_CAPABILITY_GENERATE_PDF;
    if (!formats || g_strv_contains((const char *const *)formats, "ps")) caps |= GTK_PRINT_CAPABILITY_GENERATE_PS;
    gtk_print_unix_dialog_set_manual_capabilities(dialog, caps);
    if (setup) {
        g_autoptr(GVariant) settings = g_variant_get_child_value(r->args, 4);
        g_autoptr(GVariant) page = g_variant_get_child_value(r->args, 5);
        g_autoptr(GtkPrintSettings) options = gtk_print_settings_new_from_gvariant(settings);
        gtk_print_unix_dialog_set_settings(dialog, options);
        if (g_variant_n_children(page)) {
            g_autoptr(GtkPageSetup) layout = gtk_page_setup_new_from_gvariant(page);
            if (layout) gtk_print_unix_dialog_set_page_setup(dialog, layout);
        }
    }
    GtkWidget *button = gtk_dialog_get_widget_for_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);
    gtk_button_set_label(GTK_BUTTON(button), option(r, "accept_label", "_Print"));
    gtk_style_context_add_class(gtk_widget_get_style_context(button), "primary");
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *heading = fuji_label(box, *title ? title : "Print", "heading");
    gtk_box_reorder_child(GTK_BOX(box), heading, 0);
    gtk_widget_show(heading);
    return TRUE;
}
