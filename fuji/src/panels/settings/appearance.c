#include "settings.h"

static GtkWidget *title, *stack, *gallery, *themes, *active_theme, *reset;
static GtkWidget *picker, *families, *sample, *toggle, *letters, *name, *arrow, *size, *less, *more;
static char *theme_id;
static FujiFont saved;
static const char *candidate;

static void style(GtkWidget *widget, const char *name, gboolean on) {
    GtkStyleContext *context = gtk_widget_get_style_context(widget);
    if (on) gtk_style_context_add_class(context, name);
    else gtk_style_context_remove_class(context, name);
}

static void face(GtkWidget *widget, const char *family) {
    g_autoptr(PangoAttrList) attrs = pango_attr_list_new();
    pango_attr_list_insert(attrs, pango_attr_family_new(family));
    if (GTK_IS_ENTRY(widget)) gtk_entry_set_attributes(GTK_ENTRY(widget), attrs);
    else gtk_label_set_attributes(GTK_LABEL(widget), attrs);
}

static gboolean picking(void) {
    return gtk_stack_get_visible_child(GTK_STACK(stack)) == picker;
}

static void preview(GtkWidget *card, const char *family) {
    if (!card) return;
    const FujiTheme *theme = g_object_get_data(G_OBJECT(card), "theme");
    candidate = family;
    gtk_label_set_text(GTK_LABEL(name), family);
    face(name, family);
    face(letters, family);
    face(sample, family);
    gtk_label_set_text(GTK_LABEL(title), theme->title);
    preview_desktop(theme, (FujiFont){family, saved.scale});
}

static gboolean show_choice(GtkWidget *choice) {
    const char *family = g_object_get_data(G_OBJECT(choice), "family");
    if (family) preview(active_theme, family);
    else preview(choice, saved.family);
    return FALSE;
}

static gboolean leave_choice(void) {
    GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(window));
    if (focus && gtk_widget_is_ancestor(focus, picking() ? families : themes)) show_choice(focus);
    else if (!picking()) preview(active_theme, saved.family);
    return FALSE;
}

static void watch_choice(GtkWidget *choice) {
    g_signal_connect(choice, "focus-in-event", G_CALLBACK(show_choice), NULL);
    gtk_widget_add_events(choice, GDK_POINTER_MOTION_MASK);
    g_signal_connect(choice, "motion-notify-event", G_CALLBACK(show_choice), NULL);
    g_signal_connect(choice, "leave-notify-event", G_CALLBACK(leave_choice), NULL);
}

static GtkWidget *mark_font(void) {
    GtkWidget *active = NULL;
    g_autoptr(GList) buttons = gtk_container_get_children(GTK_CONTAINER(families));
    for (GList *it = buttons; it; it = it->next) {
        GtkWidget *mark = g_object_get_data(it->data, "mark");
        gboolean selected = g_object_get_data(it->data, "family") == saved.family;
        gtk_label_set_text(GTK_LABEL(mark), selected ? "✓" : "");
        if (selected) active = it->data;
    }
    g_autofree char *percent = g_strdup_printf("%d%%", saved.scale);
    gtk_label_set_text(GTK_LABEL(size), percent);
    gtk_widget_set_sensitive(less, saved.scale > FUJI_FONT_MIN);
    gtk_widget_set_sensitive(more, saved.scale < FUJI_FONT_MAX);
    return active;
}

void appearance_theme(const FujiTheme *theme) {
    g_free(theme_id);
    theme_id = g_strdup(theme->id);
    saved = theme->font;
    if (!themes) return;
    g_autoptr(GList) buttons = gtk_container_get_children(GTK_CONTAINER(themes));
    for (GList *it = buttons; it; it = it->next) {
        GtkLabel *mark = g_object_get_data(it->data, "mark");
        gboolean active = g_str_equal(gtk_widget_get_name(it->data), theme_id);
        gtk_label_set_text(mark, active ? "✓" : "▰");
        style(it->data, "current", active);
        if (active) active_theme = it->data;
    }
    mark_font();
    preview(active_theme, picking() && candidate ? candidate : saved.family);
}

static void reveal_theme(void) {
    if (!active_theme || picking()) return;
    GtkAllocation rect;
    gtk_widget_get_allocation(active_theme, &rect);
    gtk_adjustment_clamp_page(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(gallery)),
                              rect.y, rect.y + rect.height);
}

static void set_picker(gboolean open) {
    gtk_stack_set_visible_child(GTK_STACK(stack), open ? picker : gallery);
    style(toggle, "open", open);
    gtk_label_set_text(GTK_LABEL(arrow), open ? "󰅃" : "󰅀");
    appearance_hint(open);
    preview(active_theme, saved.family);
    gtk_widget_grab_focus(open ? mark_font() : toggle);
    if (!open) reveal_theme();
}

void appearance_focus(void) {
    if (!active_theme) return;
    if (picking()) set_picker(FALSE);
    preview(active_theme, saved.family);
    gtk_widget_grab_focus(active_theme);
    reveal_theme();
}

static void toggle_picker(void) {
    set_picker(!picking());
}

static void apply_font(FujiFont next) {
    g_autoptr(GError) error = NULL;
    if (fuji_save_font(next, &error)) {
        saved = next;
        mark_font();
        preview(active_theme, picking() ? candidate : saved.family);
    }
    page_status(APPEARANCE, error ? error->message : "");
}

static void choose_font(GtkWidget *choice) {
    const char *family = g_object_get_data(G_OBJECT(choice), "family");
    apply_font((FujiFont){family, saved.scale});
    if (saved.family == family) set_picker(FALSE);
}

static void resize_text(GtkWidget *button) {
    int step = button == less ? -FUJI_FONT_STEP : FUJI_FONT_STEP;
    apply_font((FujiFont){saved.family, CLAMP(saved.scale + step, FUJI_FONT_MIN, FUJI_FONT_MAX)});
}

static void reset_font(void) {
    if (picking()) set_picker(FALSE);
    apply_font((FujiFont){fuji_fonts[0], 100});
}

static void choose_theme(GtkWidget *choice) {
    const char *id = gtk_widget_get_name(choice);
    if (g_str_equal(id, theme_id)) return;
    g_autoptr(GError) error = NULL;
    fuji_apply_theme(id, TRUE, &error);
    page_status(APPEARANCE, error ? error->message : "");
}

static void add_theme(FujiTheme *theme, guint i) {
    GtkWidget *card = gtk_button_new();
    style(card, "print", TRUE);
    gtk_widget_set_name(card, theme->id);
    atk_object_set_name(gtk_widget_get_accessible(card), theme->title);
    gtk_grid_attach(GTK_GRID(themes), card, i % 4, i / 4, 1, 1);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(card), box);
    GtkWidget *picture = gtk_image_new();
    g_autoptr(GdkPixbuf) thumbnail = fuji_thumbnail(theme->id);
    if (thumbnail) {
        g_autoptr(GdkPixbuf) crop = gdk_pixbuf_new_subpixbuf(thumbnail, 0, 14, 320, 152);
        cairo_surface_t *surface = gdk_cairo_surface_create_from_pixbuf(crop, 2, NULL);
        gtk_image_set_from_surface(GTK_IMAGE(picture), surface);
        cairo_surface_destroy(surface);
    }
    gtk_container_add(GTK_CONTAINER(box), picture);
    GtkWidget *line = row(box);
    gtk_box_set_spacing(GTK_BOX(line), 6);
    style(line, "caption", TRUE);
    GtkWidget *mark = fuji_label(line, "", "swatch");
    gtk_widget_set_size_request(mark, 17, -1);
    g_autoptr(GtkCssProvider) color = gtk_css_provider_new();
    g_autofree char *rule = g_strdup_printf("button:not(.current) label { color: #%s; }", theme->accent);
    gtk_css_provider_load_from_data(color, rule, -1, NULL);
    gtk_style_context_add_provider(gtk_widget_get_style_context(mark), GTK_STYLE_PROVIDER(color), FUJI_STYLE_PRIORITY + 1);
    g_object_set_data(G_OBJECT(card), "mark", mark);
    g_object_set_data(G_OBJECT(card), "theme", theme);
    caption(line, theme->title);
    watch_choice(card);
    g_signal_connect(card, "clicked", G_CALLBACK(choose_theme), NULL);
}

static void font_controls(GtkWidget *panel) {
    GtkWidget *line = row(panel);
    style(line, "type-controls", TRUE);
    gtk_box_set_spacing(GTK_BOX(line), 14);
    fuji_label(line, "Interface font", NULL);
    toggle = gtk_button_new();
    atk_object_set_name(gtk_widget_get_accessible(toggle), "Interface font");
    gtk_widget_set_size_request(toggle, 224, -1);
    gtk_container_add(GTK_CONTAINER(line), toggle);
    GtkWidget *content = row(toggle);
    letters = fuji_label(content, "Aa", "letters");
    name = caption(content, "");
    style(name, "family", TRUE);
    arrow = fuji_label(content, "󰅀", "arrow");
    g_signal_connect(toggle, "clicked", G_CALLBACK(toggle_picker), NULL);
    gtk_widget_set_margin_start(fuji_label(line, "Text size", NULL), 12);
    GtkWidget *steps = row(line);
    gtk_box_set_spacing(GTK_BOX(steps), 2);
    less = button(steps, "−", G_CALLBACK(resize_text), NULL);
    size = fuji_label(steps, "", "percent");
    gtk_label_set_xalign(GTK_LABEL(size), .5);
    more = button(steps, "+", G_CALLBACK(resize_text), NULL);
    atk_object_set_name(gtk_widget_get_accessible(less), "Decrease text size");
    atk_object_set_name(gtk_widget_get_accessible(more), "Increase text size");
    reset = button(line, "󰑓  Reset", G_CALLBACK(reset_font), NULL);
    style(reset, "reset", TRUE);
    gtk_widget_set_hexpand(reset, TRUE);
    gtk_widget_set_halign(reset, GTK_ALIGN_END);
    gtk_widget_set_tooltip_text(reset, "Restore the default interface font and size");
}

static void font_picker(void) {
    picker = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_name(picker, "font-picker");
    gtk_container_add(GTK_CONTAINER(stack), picker);
    families = gtk_grid_new();
    gtk_grid_set_column_homogeneous(GTK_GRID(families), TRUE);
    gtk_grid_set_row_homogeneous(GTK_GRID(families), TRUE);
    gtk_box_pack_start(GTK_BOX(picker), families, TRUE, TRUE, 0);
    for (int i = 0; fuji_fonts[i]; i++) {
        const char *family = fuji_fonts[i];
        GtkWidget *item = gtk_button_new();
        gtk_grid_attach(GTK_GRID(families), item, i % 2, i / 2, 1, 1);
        atk_object_set_name(gtk_widget_get_accessible(item), family);
        GtkWidget *line = row(item);
        face(fuji_label(line, "Aa", "letters"), family);
        GtkWidget *label = caption(line, family);
        style(label, "family", TRUE);
        face(label, family);
        if (!i) fuji_label(line, "Default", "muted");
        g_object_set_data(G_OBJECT(item), "family", (gpointer)family);
        g_object_set_data(G_OBJECT(item), "mark", fuji_label(line, "", "highlight"));
        watch_choice(item);
        g_signal_connect(item, "clicked", G_CALLBACK(choose_font), NULL);
    }
    GtkWidget *line = row(picker);
    style(line, "sample", TRUE);
    GtkWidget *label = fuji_label(line, "Preview text", "muted");
    sample = gtk_entry_new();
    gtk_label_set_mnemonic_widget(GTK_LABEL(label), sample);
    gtk_entry_set_text(GTK_ENTRY(sample), "Fuji Express  ·  Platform 01  ·  08:15");
    gtk_entry_set_icon_from_icon_name(GTK_ENTRY(sample), GTK_ENTRY_ICON_SECONDARY, "document-edit-symbolic");
    gtk_box_pack_start(GTK_BOX(line), sample, TRUE, TRUE, 0);
}

void appearance_page(GtkWidget *panel) {
    title = fuji_label(panel_header(panel, "appearance", 0), "", "highlight");
    gtk_container_add(GTK_CONTAINER(panel), desktop_preview());
    font_controls(panel);
    stack = gtk_stack_new();
    gtk_box_pack_start(GTK_BOX(panel), stack, TRUE, TRUE, 0);
    gallery = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(gallery), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_can_focus(gallery, FALSE);
    gtk_container_add(GTK_CONTAINER(stack), gallery);
    font_picker();
    themes = gtk_grid_new();
    gtk_grid_set_column_homogeneous(GTK_GRID(themes), TRUE);
    gtk_grid_set_column_spacing(GTK_GRID(themes), 16);
    gtk_grid_set_row_spacing(GTK_GRID(themes), 16);
    gtk_container_add(GTK_CONTAINER(gallery), themes);
    g_signal_connect(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(gallery)),
                     "changed", G_CALLBACK(reveal_theme), NULL);
    g_autoptr(GError) error = NULL;
    GPtrArray *catalog = fuji_catalog(&error);
    if (!catalog) { page_status(APPEARANCE, error->message); return; }
    g_object_set_data_full(G_OBJECT(themes), "catalog", catalog, (GDestroyNotify)g_ptr_array_unref);
    for (guint i = 0; i < catalog->len; i++) add_theme(catalog->pdata[i], i);
    const FujiTheme *theme = fuji_selected(catalog);
    FujiTheme initial = *theme;
    initial.font = saved;
    appearance_theme(&initial);
}

gboolean appearance_key(guint key) {
    GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(window));
    if (key == GDK_KEY_Escape && picking()) {
        set_picker(FALSE);
        return TRUE;
    }
    if (!focus) return FALSE;
    gboolean fonts = gtk_widget_is_ancestor(focus, families);
    gboolean cards = gtk_widget_is_ancestor(focus, themes);
    if (key == GDK_KEY_Tab) {
        if (cards) preview(active_theme, saved.family);
        if (fonts) gtk_widget_grab_focus(sample);
        else if (cards || focus == sample) gtk_widget_grab_focus(toggle);
        else if (focus == toggle && gtk_widget_is_sensitive(less)) gtk_widget_grab_focus(less);
        else if (focus == toggle || focus == less)
            gtk_widget_grab_focus(gtk_widget_is_sensitive(more) ? more : reset);
        else if (focus == more) gtk_widget_grab_focus(reset);
        else if (focus == reset) gtk_widget_grab_focus(picking() ? mark_font() : active_theme);
        else return FALSE;
        return TRUE;
    }
    if (key == GDK_KEY_Return || key == GDK_KEY_KP_Enter) {
        if (focus == sample) {
            apply_font((FujiFont){candidate, saved.scale});
            set_picker(FALSE);
            return TRUE;
        }
        return gtk_window_activate_focus(GTK_WINDOW(window));
    }
    if (!fonts && !cards) return FALSE;
    GtkDirectionType direction;
    switch (key) {
    case GDK_KEY_h: case GDK_KEY_Left: direction = GTK_DIR_LEFT; break;
    case GDK_KEY_l: case GDK_KEY_Right: direction = GTK_DIR_RIGHT; break;
    case GDK_KEY_j: case GDK_KEY_Down: direction = GTK_DIR_DOWN; break;
    case GDK_KEY_k: case GDK_KEY_Up: direction = GTK_DIR_UP; break;
    default: return FALSE;
    }
    gtk_style_context_add_class(gtk_widget_get_style_context(window), "keyboard");
    gtk_widget_child_focus(fonts ? families : themes, direction);
    return TRUE;
}
