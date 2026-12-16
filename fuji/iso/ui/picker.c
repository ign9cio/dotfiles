#include "installer.h"

static const char *row_id(GtkListBoxRow *row) {
    return g_object_get_data(G_OBJECT(row), "id");
}

const char *picker_value(Picker *p) {
    return p->selected ? row_id(p->selected) : NULL;
}

static void choose(GtkListBox *list, GtkListBoxRow *row, Picker *p) {
    p->selected = row;
    gtk_list_box_select_row(list, row);
    GtkWidget *name = gtk_bin_get_child(GTK_BIN(row));
    gtk_label_set_text(GTK_LABEL(p->label), gtk_label_get_text(GTK_LABEL(name)));
    gtk_popover_popdown(GTK_POPOVER(p->popover));
}

static gboolean matches(GtkListBoxRow *row, gpointer data) {
    Picker *p = data;
    const char *query = gtk_entry_get_text(GTK_ENTRY(p->search));
    return !*query || g_str_match_string(query, g_object_get_data(G_OBJECT(row), "terms"), TRUE);
}

static void search_changed(GtkEntry *entry G_GNUC_UNUSED, Picker *p) {
    GtkListBox *list = GTK_LIST_BOX(p->list);
    gtk_list_box_invalidate_filter(list);
    for (int i = 0; ; i++) {
        GtkListBoxRow *row = gtk_list_box_get_row_at_index(list, i);
        if (!row || gtk_widget_get_child_visible(GTK_WIDGET(row))) {
            gtk_list_box_select_row(list, row);
            break;
        }
    }
}

static gboolean search_key(GtkWidget *entry G_GNUC_UNUSED, GdkEventKey *event, Picker *p) {
    GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(p->list));
    switch (event->keyval) {
    case GDK_KEY_Down:
        if (row) gtk_widget_grab_focus(GTK_WIDGET(row));
        return TRUE;
    case GDK_KEY_Return:
    case GDK_KEY_KP_Enter:
        if (row) choose(GTK_LIST_BOX(p->list), row, p);
        return TRUE;
    case GDK_KEY_Escape:
        gtk_popover_popdown(GTK_POPOVER(p->popover));
        return TRUE;
    default:
        return FALSE;
    }
}

static void open_picker(GtkWidget *button, Picker *p) {
    gtk_entry_set_text(GTK_ENTRY(p->search), "");
    search_changed(GTK_ENTRY(p->search), p);
    if (p->selected) gtk_list_box_select_row(GTK_LIST_BOX(p->list), p->selected);
    gtk_widget_set_size_request(p->popover, gtk_widget_get_allocated_width(button), -1);
    gtk_popover_popup(GTK_POPOVER(p->popover));
    gtk_widget_grab_focus(p->search);
}

void picker_init(Picker *p, GtkWidget *box, const char *title) {
    GtkWidget *caption = label(box, title, "caption");
    p->button = gtk_button_new();
    style(p->button, "picker");
    gtk_container_add(GTK_CONTAINER(box), p->button);
    gtk_label_set_mnemonic_widget(GTK_LABEL(caption), p->button);
    GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(p->button), line);
    p->label = label(line, "Choose a drive", "value");
    gtk_widget_set_hexpand(p->label, TRUE);
    gtk_label_set_ellipsize(GTK_LABEL(p->label), PANGO_ELLIPSIZE_END);
    label(line, "", "symbol");

    p->popover = gtk_popover_new(p->button);
    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_container_add(GTK_CONTAINER(p->popover), body);
    p->search = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(p->search), "Search");
    gtk_container_add(GTK_CONTAINER(body), p->search);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scroll), 196);
    gtk_container_add(GTK_CONTAINER(body), scroll);
    p->list = gtk_list_box_new();
    gtk_container_add(GTK_CONTAINER(scroll), p->list);
    GtkWidget *empty = gtk_label_new("No matches");
    gtk_widget_show(empty);
    gtk_list_box_set_placeholder(GTK_LIST_BOX(p->list), empty);
    gtk_list_box_set_filter_func(GTK_LIST_BOX(p->list), matches, p, NULL);
    g_signal_connect(p->list, "row-activated", G_CALLBACK(choose), p);
    g_signal_connect(p->button, "clicked", G_CALLBACK(open_picker), p);
    g_signal_connect(p->search, "changed", G_CALLBACK(search_changed), p);
    g_signal_connect(p->search, "key-press-event", G_CALLBACK(search_key), p);
    gtk_widget_show_all(body);
}

void picker_add(Picker *p, const char *id, const char *name) {
    GtkWidget *row = gtk_list_box_row_new();
    GtkWidget *text = gtk_label_new(name);
    gtk_label_set_xalign(GTK_LABEL(text), 0);
    gtk_label_set_ellipsize(GTK_LABEL(text), PANGO_ELLIPSIZE_END);
    gtk_container_add(GTK_CONTAINER(row), text);
    g_object_set_data_full(G_OBJECT(row), "id", g_strdup(id), g_free);
    g_object_set_data_full(G_OBJECT(row), "terms", g_strconcat(name, " ", id, NULL), g_free);
    gtk_widget_show_all(row);
    gtk_container_add(GTK_CONTAINER(p->list), row);
}

void picker_select(Picker *p, const char *id) {
    GtkListBox *list = GTK_LIST_BOX(p->list);
    for (int i = 0; ; i++) {
        GtkListBoxRow *row = gtk_list_box_get_row_at_index(list, i);
        if (!row) break;
        if (g_str_equal(row_id(row), id)) {
            choose(list, row, p);
            break;
        }
    }
}

void picker_clear(Picker *p) {
    p->selected = NULL;
    gtk_label_set_text(GTK_LABEL(p->label), "Choose a drive");
    GtkListBoxRow *row;
    while ((row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(p->list), 0)))
        gtk_widget_destroy(GTK_WIDGET(row));
}
