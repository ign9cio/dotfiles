#include "portal.h"

static void choose_filter(GtkComboBox *combo, GtkFileChooser *chooser) {
    GPtrArray *filters = g_object_get_data(G_OBJECT(combo), "filters");
    int index = gtk_combo_box_get_active(combo);
    if (index < 0) return;
    GtkFileFilter *filter = filters->pdata[index];
    gtk_file_chooser_set_filter(chooser, filter);
    gtk_widget_set_tooltip_text(GTK_WIDGET(combo), gtk_file_filter_get_name(filter));
}

/* Set the active filter directly. Adding filters to GtkFileChooserWidget
 * would also create a second full-width control below the file list. */
static GtkWidget *filters(Request *r, GtkFileChooser *chooser, gboolean save) {
    g_autoptr(GVariant) list = g_variant_lookup_value(r->options, "filters", G_VARIANT_TYPE("a(sa(us))"));
    g_autoptr(GVariant) current = g_variant_lookup_value(r->options, "current_filter", G_VARIANT_TYPE("(sa(us))"));
    gsize count = list ? g_variant_n_children(list) : 0;
    if (!count && !current) return NULL;
    g_autoptr(GPtrArray) choices = g_ptr_array_new_with_free_func(g_object_unref);
    gboolean unrestricted = FALSE;
    int active = 0;
    for (gsize i = 0; i < MAX(count, 1); i++) {
        GVariant *spec = count ? g_variant_get_child_value(list, i) : g_variant_ref(current);
        GtkFileFilter *filter = gtk_file_filter_new();
        g_object_set_data_full(G_OBJECT(filter), "spec", spec, (GDestroyNotify)g_variant_unref);
        const char *name, *pattern;
        guint kind;
        g_autoptr(GVariantIter) iter = NULL;
        g_variant_get(spec, "(&sa(us))", &name, &iter);
        gtk_file_filter_set_name(filter, name);
        while (g_variant_iter_next(iter, "(u&s)", &kind, &pattern)) {
            if (kind == 0 && g_str_equal(pattern, "*")) unrestricted = TRUE;
            if (kind == 0) gtk_file_filter_add_pattern(filter, pattern);
            if (kind == 1) gtk_file_filter_add_mime_type(filter, pattern);
        }
        g_ptr_array_add(choices, g_object_ref_sink(filter));
        if (current && g_variant_equal(current, spec)) active = i;
    }
    if (choices->len == 1 && unrestricted) {
        gtk_file_chooser_set_filter(chooser, choices->pdata[0]);
        return NULL;
    }
    GtkWidget *combo = gtk_combo_box_text_new();
    gtk_widget_set_name(combo, "file-type");
    atk_object_set_name(gtk_widget_get_accessible(combo), "File type");
    for (guint i = 0; i < choices->len; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), gtk_file_filter_get_name(choices->pdata[i]));
    g_autoptr(GList) cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(combo));
    g_object_set(cells->data, "ellipsize", PANGO_ELLIPSIZE_END, "max-width-chars", save ? 30 : 16, NULL);
    g_object_set_data_full(G_OBJECT(combo), "filters", g_steal_pointer(&choices), (GDestroyNotify)g_ptr_array_unref);
    g_signal_connect_object(combo, "changed", G_CALLBACK(choose_filter), chooser, 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), active);
    return combo;
}

/* SaveFiles supplies basenames, not paths. Reserve names within the batch too. */
static gboolean batch(Request *r, GtkFileChooser *chooser, GVariantBuilder *uris) {
    g_autofree char *dir = gtk_file_chooser_get_filename(chooser);
    g_autoptr(GVariant) files = g_variant_lookup_value(r->options, "files", G_VARIANT_TYPE("aay"));
    if (!dir || !files || !g_variant_n_children(files)) return FALSE;
    g_autoptr(GHashTable) used = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    GVariantIter iter;
    const char *name;
    g_variant_iter_init(&iter, files);
    while (g_variant_iter_next(&iter, "^&ay", &name)) {
        if (!*name || strchr(name, '/') || !strcmp(name, ".") || !strcmp(name, "..")) return FALSE;
        const char *ext = strrchr(name, '.');
        if (!ext || ext == name) ext = name + strlen(name);
        g_autofree char *path = g_build_filename(dir, name, NULL);
        for (guint n = 1; g_hash_table_contains(used, path) ||
             g_file_test(path, G_FILE_TEST_EXISTS | G_FILE_TEST_IS_SYMLINK); n++) {
            g_free(path);
            path = g_strdup_printf("%s/%.*s (%u)%s", dir, (int)(ext-name), name, n, ext);
        }
        g_autofree char *uri = g_filename_to_uri(path, NULL, NULL);
        if (!uri) return FALSE;
        g_variant_builder_add(uris, "s", uri);
        g_hash_table_add(used, g_steal_pointer(&path));
    }
    return TRUE;
}

static void replace(GtkDialog *dialog, int id, Request *r) {
    r->confirm = NULL;
    gtk_widget_destroy(GTK_WIDGET(dialog));
    if (id == GTK_RESPONSE_ACCEPT) gtk_dialog_response(GTK_DIALOG(r->window), GTK_RESPONSE_ACCEPT);
    else g_clear_pointer(&r->destination, g_free);
}

static char *destination(Request *r) {
    if (r->destination) return g_strdup(r->destination);
    const char *name = gtk_entry_get_text(GTK_ENTRY(r->entry));
    if (!*name || strchr(name, '/') || !strcmp(name, ".") || !strcmp(name, "..")) return NULL;
    g_autofree char *folder = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(r->chooser));
    if (!folder) folder = gtk_file_chooser_get_current_folder(GTK_FILE_CHOOSER(r->chooser));
    if (!folder) return NULL;
    g_autofree char *path = g_build_filename(folder, name, NULL);
    if (g_file_test(path, G_FILE_TEST_IS_DIR)) return NULL;
    if (g_file_test(path, G_FILE_TEST_EXISTS | G_FILE_TEST_IS_SYMLINK)) {
        Request prompt = {.method = "Replace"};
        GtkWidget *box = dialog_panel(&prompt, "Replace existing file?", "_Cancel", "_Replace", TRUE);
        r->destination = g_strdup(path);
        r->confirm = prompt.window;
        GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
        gtk_container_add(GTK_CONTAINER(box), line);
        gtk_container_add(GTK_CONTAINER(line), gtk_image_new_from_icon_name("text-x-generic-symbolic", GTK_ICON_SIZE_DIALOG));
        GtkWidget *details = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        gtk_container_add(GTK_CONTAINER(line), details);
        GtkWidget *filename = fuji_label(details, name, "strong");
        gtk_label_set_max_width_chars(GTK_LABEL(filename), 44);
        gtk_label_set_ellipsize(GTK_LABEL(filename), PANGO_ELLIPSIZE_MIDDLE);
        g_autofree char *display = g_filename_display_name(folder);
        GtkWidget *label = fuji_label(details, display, "muted");
        gtk_label_set_max_width_chars(GTK_LABEL(label), 55);
        gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_MIDDLE);
        gtk_window_set_transient_for(GTK_WINDOW(r->confirm), GTK_WINDOW(r->window));
        gtk_window_set_modal(GTK_WINDOW(r->confirm), TRUE);
        gtk_window_set_decorated(GTK_WINDOW(r->confirm), FALSE);
        fuji_keyboard_focus(r->confirm);
        g_signal_connect(r->confirm, "response", G_CALLBACK(replace), r);
        gtk_widget_show_all(r->confirm);
        gtk_widget_grab_focus(gtk_dialog_get_widget_for_response(GTK_DIALOG(r->confirm), GTK_RESPONSE_CANCEL));
        return NULL;
    }
    return g_steal_pointer(&path);
}

static gboolean selected(Request *r, GVariantBuilder *out) {
    GtkFileChooser *chooser = GTK_FILE_CHOOSER(r->chooser);
    g_auto(GVariantBuilder) uris = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE_STRING_ARRAY);
    if (g_str_equal(r->method, "SaveFile")) {
        g_autofree char *path = destination(r);
        if (!path) return FALSE;
        g_autofree char *uri = g_filename_to_uri(path, NULL, NULL);
        if (!uri) return FALSE;
        g_variant_builder_add(&uris, "s", uri);
    } else if (g_str_equal(r->method, "SaveFiles")) {
        if (!batch(r, chooser, &uris)) return FALSE;
    } else {
        g_autoslist(GFile) names = gtk_file_chooser_get_files(chooser);
        if (!names) return FALSE;
        for (GSList *it = names; it; it = it->next) {
            if (!g_file_is_native(it->data)) return FALSE;
            g_autofree char *uri = g_file_get_uri(it->data);
            if (!uri) return FALSE;
            g_variant_builder_add(&uris, "s", uri);
        }
    }
    g_variant_builder_add(out, "{sv}", "uris", g_variant_builder_end(&uris));
    GtkFileFilter *filter = gtk_file_chooser_get_filter(chooser);
    GVariant *spec = filter ? g_object_get_data(G_OBJECT(filter), "spec") : NULL;
    if (spec) g_variant_builder_add(out, "{sv}", "current_filter", spec);
    return TRUE;
}

static void activate(GtkFileChooser *chooser G_GNUC_UNUSED, Request *r) {
    if (!gtk_widget_is_sensitive(gtk_dialog_get_widget_for_response(GTK_DIALOG(r->window), GTK_RESPONSE_ACCEPT))) return;
    gtk_dialog_response(GTK_DIALOG(r->window), GTK_RESPONSE_ACCEPT);
}

static void find(GtkButton *button G_GNUC_UNUSED, Request *r) {
    g_signal_emit_by_name(r->chooser, "search-shortcut");
}

static void selection(GtkFileChooser *chooser, Request *r) {
    if (r->preview) gtk_popover_popdown(GTK_POPOVER(r->preview));
    g_autofree char *path = gtk_file_chooser_get_filename(chooser);
    gboolean valid = path != NULL;
    if (r->entry) {
        const char *name = gtk_entry_get_text(GTK_ENTRY(r->entry));
        if (path) {
            g_autofree char *value = g_filename_display_name(path);
            gtk_label_set_text(GTK_LABEL(r->panel), value);
        }
        valid = valid && *name && !strchr(name, '/') && strcmp(name, "..") && strcmp(name, ".");
        if (valid) {
            g_autofree char *file = g_build_filename(path, name, NULL);
            valid = !g_file_test(file, G_FILE_TEST_IS_DIR);
        }
    } else if (valid && gtk_file_chooser_get_action(chooser) == GTK_FILE_CHOOSER_ACTION_OPEN)
        valid = !g_file_test(path, G_FILE_TEST_IS_DIR);
    gtk_dialog_set_response_sensitive(GTK_DIALOG(r->window), GTK_RESPONSE_ACCEPT, valid);
}

static void name_changed(GtkEntry *entry G_GNUC_UNUSED, Request *r) {
    selection(GTK_FILE_CHOOSER(r->chooser), r);
}

static GtkWidget *field(GtkWidget *box, const char *title, GtkWidget *value) {
    GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(box), line);
    gtk_widget_set_size_request(fuji_label(line, title, "muted"), 108, -1);
    gtk_box_pack_start(GTK_BOX(line), value, TRUE, TRUE, 0);
    return value;
}

static void browse(GtkToggleButton *button, Request *r) {
    gboolean open = gtk_toggle_button_get_active(button);
    gtk_widget_set_visible(r->chooser, open);
    if (!open) gtk_widget_grab_focus(r->entry);
}

/* GTK 3 moves the cursor to row zero after loading an Open dialog. Don't
 * turn that programmatic move into a selection on the user's behalf. */
static void initial_row(GtkTreeSelection *selection, GtkTreeView *view) {
    if (!g_object_get_data(G_OBJECT(view), "loading")) return;
    g_autoptr(GtkTreePath) path = NULL;
    gtk_tree_view_get_cursor(view, &path, NULL);
    if (!path || !gtk_tree_selection_path_is_selected(selection, path)) return;
    g_object_set_data(G_OBJECT(view), "loading", NULL);
    g_autoptr(GdkEvent) event = gtk_get_current_event();
    if (!event && gtk_tree_path_get_indices(path)[0] == 0)
        gtk_tree_selection_unselect_all(selection);
}

static void loading(GtkTreeView *view) {
    g_object_set_data(G_OBJECT(view), "loading", GINT_TO_POINTER(TRUE));
}

/* GtkFileChooserWidget is a composite; focus its visible file list, not
 * the first toolbar button in the container's tab order. */
static void focus_files(GtkWidget *widget, gpointer data) {
    if (!gtk_widget_get_mapped(widget)) return;
    if (GTK_IS_TREE_VIEW(widget)) {
        GtkTreeView *view = GTK_TREE_VIEW(widget);
        if (data && !g_object_get_data(G_OBJECT(view), "watching")) {
            g_object_set_data(G_OBJECT(view), "watching", GINT_TO_POINTER(TRUE));
            loading(view);
            g_signal_connect(view, "notify::model", G_CALLBACK(loading), NULL);
            g_signal_connect(gtk_tree_view_get_selection(view), "changed", G_CALLBACK(initial_row), view);
        }
        gtk_widget_grab_focus(widget);
    } else if (GTK_IS_CONTAINER(widget)) gtk_container_forall(GTK_CONTAINER(widget), focus_files, data);
}

static void compact_save(Request *r, GtkWidget *box, const char *name, GtkWidget *combo) {
    r->entry = field(box, "File name", gtk_entry_new());
    gtk_entry_set_activates_default(GTK_ENTRY(r->entry), TRUE);
    gtk_entry_set_text(GTK_ENTRY(r->entry), name ? name : "");
    gtk_widget_grab_focus(r->entry);
    const char *ext = name ? strrchr(name, '.') : NULL;
    gtk_editable_select_region(GTK_EDITABLE(r->entry), 0, ext && ext != name ? g_utf8_pointer_to_offset(name, ext) : -1);
    r->panel = field(box, "Save in", gtk_label_new(""));
    gtk_label_set_ellipsize(GTK_LABEL(r->panel), PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_xalign(GTK_LABEL(r->panel), 0);
    gtk_label_set_max_width_chars(GTK_LABEL(r->panel), 38);
    if (combo) field(box, "File type", combo);
    GtkWidget *toggle = gtk_toggle_button_new_with_mnemonic("_Browse folders  ›");
    r->browse = toggle;
    gtk_widget_set_halign(toggle, GTK_ALIGN_START);
    gtk_container_add(GTK_CONTAINER(box), toggle);
    g_signal_connect(toggle, "toggled", G_CALLBACK(browse), r);
    g_signal_connect(r->entry, "changed", G_CALLBACK(name_changed), r);
    gtk_widget_set_no_show_all(r->chooser, TRUE);
}

static void decoded(GObject *object G_GNUC_UNUSED, GAsyncResult *result, gpointer data) {
    g_autoptr(GtkImage) image = data;
    g_autoptr(GdkPixbuf) pix = gdk_pixbuf_new_from_stream_finish(result, NULL);
    if (pix && gtk_widget_get_parent(GTK_WIDGET(image))) gtk_image_set_from_pixbuf(image, pix);
}

static void opened(GObject *object, GAsyncResult *result, gpointer data) {
    g_autoptr(GFileInputStream) stream = g_file_read_finish(G_FILE(object), result, NULL);
    if (!stream || !gtk_widget_get_parent(data)) {
        g_object_unref(data);
        return;
    }
    gdk_pixbuf_new_from_stream_at_scale_async(G_INPUT_STREAM(stream), 400, 232, TRUE, NULL, decoded, data);
}

static void preview(Request *r) {
    g_autoptr(GFile) file = gtk_file_chooser_get_file(GTK_FILE_CHOOSER(r->chooser));
    if (!file) return;
    g_autoptr(GFileInfo) info = g_file_query_info(file, "standard::display-name,standard::size,standard::type,"
        "standard::content-type,standard::icon", 0, NULL, NULL);
    if (!info) return;
    if (r->preview) gtk_widget_destroy(r->preview);
    r->preview = gtk_popover_new(r->chooser);
    GtkAllocation a;
    gtk_widget_get_allocation(r->chooser, &a);
    GdkRectangle anchor = {a.width / 2, a.height - 12, 1, 1};
    gtk_popover_set_pointing_to(GTK_POPOVER(r->preview), &anchor);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 12);
    gtk_container_add(GTK_CONTAINER(r->preview), box);
    GtkWidget *image = gtk_image_new_from_gicon(g_file_info_get_icon(info), GTK_ICON_SIZE_DIALOG);
    gtk_container_add(GTK_CONTAINER(box), image);
    const char *type = g_file_info_get_content_type(info);
    if (type && g_str_has_prefix(type, "image/") && g_file_info_get_file_type(info) == G_FILE_TYPE_REGULAR)
        g_file_read_async(file, G_PRIORITY_DEFAULT, NULL, opened, g_object_ref(image));
    g_autofree char *size = g_format_size(g_file_info_get_size(info));
    g_autofree char *caption = g_strdup_printf("%s  ·  %s", g_file_info_get_display_name(info), size);
    GtkWidget *label = fuji_label(box, caption, "muted");
    gtk_label_set_max_width_chars(GTK_LABEL(label), 48);
    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_MIDDLE);
    gtk_widget_show_all(box);
    gtk_popover_popup(GTK_POPOVER(r->preview));
}

static gboolean shortcuts(GtkWidget *window G_GNUC_UNUSED, GdkEventKey *event, Request *r) {
    GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(r->window));
    if (event->keyval == GDK_KEY_space && !(event->state & GDK_CONTROL_MASK) && GTK_IS_TREE_VIEW(focus)) {
        preview(r);
        return TRUE;
    }
    if (!(event->state & GDK_CONTROL_MASK)) return FALSE;
    const char *action = event->keyval == GDK_KEY_l ? "location-toggle-popup" :
        event->keyval == GDK_KEY_f ? "search-shortcut" :
        event->keyval == GDK_KEY_h ? "show-hidden" : NULL;
    if (!action || !g_signal_lookup(action, GTK_TYPE_FILE_CHOOSER_WIDGET)) return FALSE;
    if (r->browse) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(r->browse), TRUE);
    g_signal_emit_by_name(r->chooser, action);
    return TRUE;
}

void file_dialog(Request *r, const char *title) {
    gboolean save = g_str_equal(r->method, "SaveFile");
    gboolean folder = g_str_equal(r->method, "SaveFiles") || (!save && flag(r, "directory", FALSE));
    GtkFileChooserAction action = save || folder ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER : GTK_FILE_CHOOSER_ACTION_OPEN;
    GtkWidget *box = dialog_panel(r, save ? "Save as" : folder ? "Select folder" : "Open file",
        "_Cancel", option(r, "accept_label", save ? "_Save" : folder ? "_Select" : "_Open"), FALSE);
    if (*title) gtk_window_set_title(GTK_WINDOW(r->window), title);
    r->chooser = gtk_file_chooser_widget_new(action);
    gtk_widget_set_size_request(r->chooser, 740, 355);
    r->accept = selected;
    GtkFileChooser *chooser = GTK_FILE_CHOOSER(r->chooser);
    gtk_file_chooser_set_local_only(chooser, TRUE);
    gtk_file_chooser_set_select_multiple(chooser, g_str_equal(r->method, "OpenFile") && flag(r, "multiple", FALSE));
    const char *dir = NULL, *file = NULL;
    g_variant_lookup(r->options, "current_folder", "^&ay", &dir);
    g_variant_lookup(r->options, "current_file", "^&ay", &file);
    g_autofree char *parent = file && g_path_is_absolute(file) ? g_path_get_dirname(file) : NULL;
    g_autofree char *base = parent ? g_filename_display_basename(file) : NULL;
    if (parent) dir = parent;
    if (!dir || !g_path_is_absolute(dir) || !g_file_test(dir, G_FILE_TEST_IS_DIR)) dir = g_get_home_dir();
    gtk_file_chooser_set_current_folder(chooser, dir);
    if (!save && parent) gtk_file_chooser_set_filename(chooser, file);
    const char *name = option(r, "current_name", NULL);
    GtkWidget *combo = folder ? NULL : filters(r, chooser, save);
    if (save) compact_save(r, box, name ? name : base, combo);
    gtk_box_pack_start(GTK_BOX(box), r->chooser, TRUE, TRUE, 0);
    if (!save) {
        GtkWidget *line = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
        gtk_container_add(GTK_CONTAINER(box), line);
        GtkWidget *search = gtk_button_new_with_label("Search  Ctrl F");
        gtk_button_set_image(GTK_BUTTON(search), gtk_image_new_from_icon_name("edit-find-symbolic", GTK_ICON_SIZE_MENU));
        gtk_button_set_always_show_image(GTK_BUTTON(search), TRUE);
        g_signal_connect(search, "clicked", G_CALLBACK(find), r);
        gtk_container_add(GTK_CONTAINER(line), search);
        fuji_label(line, "Ctrl L  Path   Ctrl H  Hidden   Space  Preview", "muted");
        if (combo) gtk_box_pack_end(GTK_BOX(line), combo, FALSE, FALSE, 0);
    }
    add_choices(r, box);
    g_signal_connect(chooser, "selection-changed", G_CALLBACK(selection), r);
    g_signal_connect_after(chooser, "map", G_CALLBACK(focus_files),
                           GINT_TO_POINTER(action == GTK_FILE_CHOOSER_ACTION_OPEN && !parent));
    g_signal_connect(chooser, "current-folder-changed", G_CALLBACK(selection), r);
    if (!save) g_signal_connect(chooser, "file-activated", G_CALLBACK(activate), r);
    g_signal_connect(r->window, "key-press-event", G_CALLBACK(shortcuts), r);
    gtk_widget_show_all(box);
    if (save) gtk_widget_grab_focus(r->entry);
    selection(chooser, r);
}
