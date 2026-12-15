#include "portal.h"
#include <gio/gdesktopappinfo.h>

static GtkWidget *text(GtkWidget *box, const char *value, const char *style) {
    GtkWidget *label = fuji_label(box, value, style);
    gtk_label_set_xalign(GTK_LABEL(label), 0);
    gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
    gtk_label_set_line_wrap_mode(GTK_LABEL(label), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(label), 54);
    return label;
}

GtkWidget *app_identity(Request *r, GtkWidget *box, int size) {
    g_autofree char *id = g_strconcat(r->app, ".desktop", NULL);
    g_autoptr(GDesktopAppInfo) info = *r->app ? g_desktop_app_info_new(id) : NULL;
    g_autoptr(GdkPixbuf) icon = info ? fuji_icon(g_app_info_get_icon(G_APP_INFO(info)), size) : NULL;
    GtkWidget *image = icon ? gtk_image_new_from_pixbuf(icon) :
        gtk_image_new_from_icon_name("application-x-executable-symbolic", GTK_ICON_SIZE_BUTTON);
    gtk_image_set_pixel_size(GTK_IMAGE(image), size);
    gtk_container_add(GTK_CONTAINER(box), image);
    const char *name = info ? g_app_info_get_display_name(G_APP_INFO(info)) :
        *r->app ? r->app : "Local application";
    return text(NULL, name, size > 20 ? "strong" : "muted");
}

GtkWidget *dialog_panel(Request *r, const char *title, const char *no, const char *yes, gboolean safe) {
    r->window = gtk_dialog_new_with_buttons(title, NULL, 0, no, GTK_RESPONSE_CANCEL, yes, GTK_RESPONSE_ACCEPT, NULL);
    gtk_widget_set_name(r->window, "prompt");
    gtk_window_set_resizable(GTK_WINDOW(r->window), FALSE);
    int primary = safe ? GTK_RESPONSE_CANCEL : GTK_RESPONSE_ACCEPT;
    gtk_dialog_set_default_response(GTK_DIALOG(r->window), primary);
    GtkWidget *button = gtk_dialog_get_widget_for_response(GTK_DIALOG(r->window), primary);
    gtk_style_context_add_class(gtk_widget_get_style_context(button), "primary");
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_size_request(box, 490, -1);
    gtk_container_set_border_width(GTK_CONTAINER(box), 20);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(r->window))), box, TRUE, TRUE, 0);
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(box), header);
    GtkWidget *label = text(header, title, "heading");
    gtk_widget_set_hexpand(label, TRUE);
    if (g_str_equal(r->method, "ChooseApplication")) {
        const char *subject = option(r, "filename", option(r, "content_type", ""));
        GtkWidget *file = text(header, subject, "muted");
        gtk_label_set_max_width_chars(GTK_LABEL(file), 32);
        gtk_label_set_ellipsize(GTK_LABEL(file), PANGO_ELLIPSIZE_MIDDLE);
    } else if (!safe || g_str_equal(r->method, "PrepareInstall")) {
        GtkWidget *name = app_identity(r, header, 18);
        gtk_container_add(GTK_CONTAINER(header), name);
    }
    return box;
}

void add_choices(Request *r, GtkWidget *box) {
    g_autoptr(GVariant) choices = g_variant_lookup_value(r->options, "choices", G_VARIANT_TYPE("a(ssa(ss)s)"));
    if (!choices || !g_variant_n_children(choices)) return;
    r->choices = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    if (box) gtk_container_add(GTK_CONTAINER(box), r->choices);
    GVariantIter iter;
    GVariantIter *options;
    const char *key, *label, *initial;
    g_variant_iter_init(&iter, choices);
    while (g_variant_iter_next(&iter, "(&s&sa(ss)&s)", &key, &label, &options, &initial)) {
        GtkWidget *widget;
        if (g_variant_iter_n_children(options)) {
            text(r->choices, label, "muted");
            widget = gtk_combo_box_text_new();
            const char *id, *name;
            while (g_variant_iter_next(options, "(&s&s)", &id, &name))
                gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(widget), id, name);
            if (!gtk_combo_box_set_active_id(GTK_COMBO_BOX(widget), initial))
                gtk_combo_box_set_active(GTK_COMBO_BOX(widget), 0);
        } else {
            widget = gtk_check_button_new_with_label(label);
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(widget), !strcmp(initial, "true"));
        }
        g_variant_iter_free(options);
        g_object_set_data_full(G_OBJECT(widget), "key", g_strdup(key), g_free);
        gtk_container_add(GTK_CONTAINER(r->choices), widget);
    }
    gtk_widget_show_all(r->choices);
}

static void search(GtkSearchEntry *entry, Request *r) {
    g_autofree char *query = g_utf8_casefold(gtk_entry_get_text(GTK_ENTRY(entry)), -1);
    g_autoptr(GList) rows = gtk_container_get_children(GTK_CONTAINER(r->list));
    gtk_list_box_unselect_all(GTK_LIST_BOX(r->list));
    for (GList *it = rows; it; it = it->next) {
        gboolean match = strstr(g_object_get_data(it->data, "name"), query) != NULL;
        gtk_widget_set_visible(it->data, match);
    }
    gtk_dialog_set_response_sensitive(GTK_DIALOG(r->window), GTK_RESPONSE_ACCEPT, FALSE);
}

static void selected_app(GtkListBox *list G_GNUC_UNUSED, GtkListBoxRow *row, Request *r) {
    gtk_dialog_set_response_sensitive(GTK_DIALOG(r->window), GTK_RESPONSE_ACCEPT, row != NULL);
}

void update_apps(Request *r, GVariant *apps) {
    g_autoptr(GList) old = gtk_container_get_children(GTK_CONTAINER(r->list));
    for (GList *it = old; it; it = it->next) gtk_widget_destroy(it->data);
    const char *last = option(r, "last_choice", "");
    GVariantIter iter;
    g_variant_iter_init(&iter, apps);
    const char *id;
    while (g_variant_iter_next(&iter, "&s", &id)) {
        g_autofree char *desktop = g_strconcat(id, ".desktop", NULL);
        g_autoptr(GDesktopAppInfo) info = g_desktop_app_info_new(desktop);
        if (!info) continue;
        const char *name = g_app_info_get_display_name(G_APP_INFO(info));
        GtkWidget *row = gtk_list_box_row_new();
        GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
        gtk_container_add(GTK_CONTAINER(row), line);
        g_autoptr(GdkPixbuf) icon = fuji_icon(g_app_info_get_icon(G_APP_INFO(info)), 24);
        gtk_container_add(GTK_CONTAINER(line), icon ? gtk_image_new_from_pixbuf(icon) :
            gtk_image_new_from_icon_name("application-x-executable-symbolic", GTK_ICON_SIZE_LARGE_TOOLBAR));
        GtkWidget *label = text(line, name, NULL);
        gtk_widget_set_hexpand(label, TRUE);
        if (!strcmp(id, last)) text(line, "Last used", "muted");
        g_object_set_data_full(G_OBJECT(row), "name", g_utf8_casefold(name, -1), g_free);
        g_object_set_data_full(G_OBJECT(row), "id", g_strdup(id), g_free);
        gtk_list_box_insert(GTK_LIST_BOX(r->list), row, !strcmp(id, last) ? 0 : -1);
    }
    gtk_widget_show_all(r->list);
    search(GTK_SEARCH_ENTRY(r->entry), r);
}

static void activate(GtkListBox *list G_GNUC_UNUSED, GtkListBoxRow *row G_GNUC_UNUSED, Request *r) {
    gtk_dialog_response(GTK_DIALOG(r->window), GTK_RESPONSE_ACCEPT);
}

static gboolean navigate(GtkWidget *entry G_GNUC_UNUSED, GdkEventKey *event, Request *r) {
    if (event->keyval != GDK_KEY_Up && event->keyval != GDK_KEY_Down) return FALSE;
    GtkListBox *list = GTK_LIST_BOX(r->list);
    GtkListBoxRow *row = gtk_list_box_get_selected_row(list);
    int step = event->keyval == GDK_KEY_Up ? -1 : 1;
    int start = row ? gtk_list_box_row_get_index(row) + step : 0;
    if (!row && step < 0) {
        g_autoptr(GList) rows = gtk_container_get_children(GTK_CONTAINER(list));
        start = (int)g_list_length(rows) - 1;
    }
    for (int i = start; i >= 0; i += step) {
        row = gtk_list_box_get_row_at_index(list, i);
        if (!row) break;
        if (!gtk_widget_get_visible(GTK_WIDGET(row))) continue;
        gtk_list_box_select_row(list, row);
        GtkAllocation a;
        gtk_widget_get_allocation(GTK_WIDGET(row), &a);
        GtkAdjustment *adj = gtk_list_box_get_adjustment(list);
        if (adj) gtk_adjustment_clamp_page(adj, a.y, a.y+a.height);
        break;
    }
    return TRUE;
}

static void app_list(Request *r, GtkWidget *box) {
    r->entry = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(r->entry), "Search applications");
    gtk_entry_set_activates_default(GTK_ENTRY(r->entry), TRUE);
    gtk_container_add(GTK_CONTAINER(box), r->entry);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(scroll, 400, 178);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);
    r->list = gtk_list_box_new();
    gtk_container_add(GTK_CONTAINER(scroll), r->list);
    GtkWidget *empty = text(NULL, "No matching applications", "muted");
    gtk_widget_show(empty);
    gtk_list_box_set_placeholder(GTK_LIST_BOX(r->list), empty);
    g_signal_connect(r->list, "row-activated", G_CALLBACK(activate), r);
    g_signal_connect(r->list, "row-selected", G_CALLBACK(selected_app), r);
    g_signal_connect(r->entry, "changed", G_CALLBACK(search), r);
    g_signal_connect(r->entry, "key-press-event", G_CALLBACK(navigate), r);
    g_autoptr(GVariant) apps = g_variant_get_child_value(r->args, 3);
    update_apps(r, apps);
}

static gboolean accept(Request *r, GVariantBuilder *out) {
    if (r->list) {
        GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(r->list));
        if (!row) return FALSE;
        const char *id = g_object_get_data(G_OBJECT(row), "id");
        g_variant_builder_add(out, "{sv}", "choice", g_variant_new_string(id));
        const char *token = option(r, "activation_token", NULL);
        if (token) g_variant_builder_add(out, "{sv}", "activation_token", g_variant_new_string(token));
    } else if (r->entry) {
        const char *name = gtk_entry_get_text(GTK_ENTRY(r->entry));
        if (!*name) return FALSE;
        g_autoptr(GVariant) icon = g_variant_get_child_value(r->args, 4);
        g_variant_builder_add(out, "{sv}", "name", g_variant_new_string(name));
        g_variant_builder_add(out, "{sv}", "icon", icon);
    } else if (g_str_equal(r->method, "GetUserInformation")) {
        g_variant_builder_add(out, "{sv}", "id", g_variant_new_string(g_get_user_name()));
        g_variant_builder_add(out, "{sv}", "name", g_variant_new_string(g_get_real_name()));
        g_variant_builder_add(out, "{sv}", "image", g_variant_new_string(""));
    }
    return TRUE;
}

void prompt_dialog(Request *r) {
    gboolean apps = g_str_equal(r->method, "ChooseApplication");
    gboolean account = g_str_equal(r->method, "GetUserInformation");
    gboolean install = g_str_equal(r->method, "PrepareInstall");
    const char *title = apps ? "Open with" : account ? "Share account details?" : "Install launcher?";
    const char *yes = apps ? "_Open" : account ? "_Share" : install ? "_Install" : option(r, "grant_label", "_Allow");
    const char *no = apps || account || install ? "_Cancel" : option(r, "deny_label", "_Deny");
    if (!apps && !account && !install) g_variant_get_child(r->args, 3, "&s", &title);
    GtkWidget *box = dialog_panel(r, title, no, yes, !apps);
    r->accept = accept;
    GtkWidget *details_box = NULL;
    if (!apps && !install) {
        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 18);
        gtk_widget_set_name(card, "identity");
        gtk_container_add(GTK_CONTAINER(box), card);
        GtkWidget *name = app_identity(r, card, 34);
        details_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        gtk_container_add(GTK_CONTAINER(card), details_box);
        gtk_container_add(GTK_CONTAINER(details_box), name);
    }
    if (apps) app_list(r, box);
    else if (account) {
        const char *reason = option(r, "reason", NULL);
        if (reason) text(details_box, reason, "muted");
        g_autofree char *details = g_strdup_printf("%s  ·  %s", g_get_real_name(), g_get_user_name());
        text(details_box, details, "muted");
    } else if (install) {
        const char *name;
        g_variant_get_child(r->args, 3, "&s", &name);
        g_autoptr(GVariant) serialized = NULL;
        g_variant_get_child(r->args, 4, "v", &serialized);
        g_autoptr(GIcon) icon = g_icon_deserialize(serialized);
        g_autoptr(GdkPixbuf) pix = G_IS_BYTES_ICON(icon) ? fuji_icon(icon, 48) : NULL;
        GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);
        gtk_container_add(GTK_CONTAINER(box), line);
        if (pix) gtk_container_add(GTK_CONTAINER(line), gtk_image_new_from_pixbuf(pix));
        GtkWidget *fields = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
        gtk_box_pack_start(GTK_BOX(line), fields, TRUE, TRUE, 0);
        const char *target = option(r, "target", NULL);
        r->entry = gtk_entry_new();
        gtk_entry_set_text(GTK_ENTRY(r->entry), name);
        gtk_editable_set_editable(GTK_EDITABLE(r->entry), flag(r, "editable_name", TRUE));
        gtk_container_add(GTK_CONTAINER(fields), r->entry);
        if (target) text(fields, target, "muted");
    } else {
        for (int i = 4; i <= 5; i++) {
            const char *value;
            g_variant_get_child(r->args, i, "&s", &value);
            if (*value) text(details_box, value, "muted");
        }
        add_choices(r, box);
    }
    gtk_widget_show_all(box);
    gtk_widget_grab_focus(apps ? r->entry : gtk_dialog_get_widget_for_response(GTK_DIALOG(r->window), GTK_RESPONSE_CANCEL));
}
