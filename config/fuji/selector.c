#include "ui.h"
#include <sys/stat.h>

static GtkWidget *window, *current, *solid, *inlay;
static GHashTable *buttons_by_id;
static gboolean syncing;
static char *art;
enum { PREVIEW_WIDTH = 160, PREVIEW_HEIGHT = 90 };

static void choose(GtkWidget *button, gpointer data G_GNUC_UNUSED) {
    g_autoptr(GError) error = NULL;
    if (fuji_apply_theme(gtk_widget_get_name(button), NULL, TRUE, &error)) gtk_widget_destroy(window);
    else g_warning("%s", error->message);
}

static void change_highlight(GtkToggleButton *button, gpointer data G_GNUC_UNUSED) {
    if (syncing || !gtk_toggle_button_get_active(button)) return;
    GtkStyleContext *style = gtk_widget_get_style_context(window);
    const char *highlight = gtk_widget_get_name(GTK_WIDGET(button));
    gtk_style_context_remove_class(style, GTK_WIDGET(button) == solid ? "inlay" : "solid");
    gtk_style_context_add_class(style, highlight);
    g_autoptr(GError) error = NULL;
    if (!fuji_apply_theme(NULL, highlight, FALSE, &error)) g_warning("%s", error->message);
}

static void restyle(const FujiTheme *theme) {
    fuji_style(window, theme);
    current = g_hash_table_lookup(buttons_by_id, theme->id);
    syncing = TRUE;
    GtkWidget *active = g_str_equal(theme->highlight, "inlay") ? inlay : solid;
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(active), TRUE);
    syncing = FALSE;
    gtk_widget_queue_draw(window);
}

static gboolean key(GtkWidget *widget, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    switch (event->keyval) {
        case GDK_KEY_Return:
        case GDK_KEY_KP_Enter:
            return gtk_window_activate_focus(GTK_WINDOW(widget));
        case GDK_KEY_Tab:
        case GDK_KEY_ISO_Left_Tab:
            if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(solid)))
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(inlay), TRUE);
            else
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(solid), TRUE);
            return TRUE;
        case GDK_KEY_Left:
        case GDK_KEY_h: return gtk_widget_child_focus(widget, GTK_DIR_LEFT);
        case GDK_KEY_Down:
        case GDK_KEY_j: return gtk_widget_child_focus(widget, GTK_DIR_DOWN);
        case GDK_KEY_Up:
        case GDK_KEY_k: return gtk_widget_child_focus(widget, GTK_DIR_UP);
        case GDK_KEY_Right:
        case GDK_KEY_l: return gtk_widget_child_focus(widget, GTK_DIR_RIGHT);
        default: return FALSE;
    }
}

static GtkWidget *row(GtkWidget *panel) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_box_set_homogeneous(GTK_BOX(box), TRUE);
    gtk_container_add(GTK_CONTAINER(panel), box);
    return box;
}

/* Only decode wallpapers that changed. The inode and change time also catch
 * replacements that preserve the original modification time. */
static GdkPixbuf *thumbnail(const char *id) {
    const int width = 2 * PREVIEW_WIDTH, height = 2 * PREVIEW_HEIGHT;
    g_autofree char *path = g_strdup_printf("%s/views/%s.jpg", art, id);
    struct stat source;
    if (stat(path, &source) != 0) return NULL;
    /* All 17 previews together are under 3 MiB. Map RGB pixels directly
     * instead of decoding a second set of compressed images on every open. */
    g_autofree char *cache = g_strdup_printf("%s/fuji/preview-%s.rgb", g_get_user_cache_dir(), id);
    g_autofree char *stamp = g_strdup_printf("%lu:%ld:%ld:%dx%d\n", (unsigned long)source.st_ino,
        (long)source.st_ctime, source.st_ctim.tv_nsec, width, height);
    gsize header = strlen(stamp), size = width * height * 3;
    g_autoptr(GMappedFile) saved = g_mapped_file_new(cache, FALSE, NULL);
    if (saved && g_mapped_file_get_length(saved) == header + size &&
        !memcmp(g_mapped_file_get_contents(saved), stamp, header)) {
        g_autoptr(GBytes) bytes = g_mapped_file_get_bytes(saved);
        g_autoptr(GBytes) pixels = g_bytes_new_from_bytes(bytes, header, size);
        return gdk_pixbuf_new_from_bytes(pixels, GDK_COLORSPACE_RGB, FALSE, 8, width, height, width * 3);
    }

    GdkPixbuf *image = gdk_pixbuf_new_from_file_at_size(path, width, height, NULL);
    if (image && gdk_pixbuf_get_n_channels(image) == 3 && gdk_pixbuf_get_rowstride(image) == width * 3 &&
        gdk_pixbuf_get_byte_length(image) == size) {
        g_autofree char *data = g_malloc(header + size);
        memcpy(data, stamp, header);
        memcpy(data + header, gdk_pixbuf_read_pixels(image), size);
        g_file_set_contents_full(cache, data, header + size, G_FILE_SET_CONTENTS_CONSISTENT, 0600, NULL);
    }
    return image;
}

static GtkWidget *preview(const char *id) {
    g_autoptr(GdkPixbuf) image = thumbnail(id);
    GtkWidget *picture = gtk_image_new();
    gtk_widget_set_size_request(picture, PREVIEW_WIDTH, PREVIEW_HEIGHT);
    if (image) {
        cairo_surface_t *surface = gdk_cairo_surface_create_from_pixbuf(image, 2, NULL);
        gtk_image_set_from_surface(GTK_IMAGE(picture), surface);
        cairo_surface_destroy(surface);
    }
    return picture;
}

static gboolean swatch(GtkWidget *area, cairo_t *c, gpointer button) {
    GdkRGBA ink;
    gtk_style_context_get_color(gtk_widget_get_style_context(area), gtk_widget_get_state_flags(area), &ink);
    gdk_cairo_set_source_rgba(c, &ink);
    cairo_translate(c, 0, gtk_widget_get_allocated_height(area) / 2.);
    if (button == current) {
        cairo_move_to(c, 1, 0);
        cairo_line_to(c, 5, 4);
        cairo_line_to(c, 12, -4);
        cairo_set_line_width(c, 2);
        cairo_stroke(c);
    } else {
        cairo_move_to(c, 2, -3);
        cairo_line_to(c, 13, -3);
        cairo_line_to(c, 11, 3);
        cairo_line_to(c, 0, 3);
        cairo_fill(c);
    }
    return TRUE;
}

static void pointer(GtkButton *button, gpointer data G_GNUC_UNUSED) {
    GdkWindow *area = gtk_button_get_event_window(button);
    g_autoptr(GdkCursor) cursor = gdk_cursor_new_from_name(gdk_window_get_display(area), "pointer");
    gdk_window_set_cursor(area, cursor);
}

/* Leave keyboard focus on the theme while previewing the highlight. */
static void focus_color(GtkWindow *win G_GNUC_UNUSED, GtkWidget *button, GtkCssProvider *css) {
    if (!GTK_IS_BUTTON(button)) return;
    GdkRGBA ink;
    gtk_style_context_get_color(gtk_widget_get_style_context(button), GTK_STATE_FLAG_NORMAL, &ink);
    g_autofree char *color = gdk_rgba_to_string(&ink);
    g_autofree char *rule = g_strdup_printf("#highlights { color: %s; }", color);
    gtk_css_provider_load_from_data(css, rule, -1, NULL);
}

static GtkWidget *highlights(void) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_name(box, "highlights");
    g_autoptr(GtkCssProvider) css = gtk_css_provider_new();
    gtk_style_context_add_provider(gtk_widget_get_style_context(box), GTK_STYLE_PROVIDER(css), FUJI_STYLE_PRIORITY);
    g_signal_connect_object(window, "set-focus", G_CALLBACK(focus_color), css, 0);
    solid = gtk_radio_button_new_with_label(NULL, "Solid");
    inlay = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(solid), "Inlay");
    gtk_widget_set_name(solid, "solid");
    gtk_widget_set_name(inlay, "inlay");
    GtkWidget *buttons[] = { solid, inlay };
    for (unsigned i = 0; i < G_N_ELEMENTS(buttons); i++) {
        gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(buttons[i]), FALSE);
        gtk_widget_set_can_focus(buttons[i], FALSE);
        g_signal_connect(buttons[i], "toggled", G_CALLBACK(change_highlight), NULL);
        g_signal_connect(buttons[i], "realize", G_CALLBACK(pointer), NULL);
        gtk_container_add(GTK_CONTAINER(box), buttons[i]);
    }
    return box;
}

static void card(GtkWidget *row, const char *id, const char *color, const char *title) {
    GtkWidget *button = gtk_button_new();
    gtk_widget_set_name(button, id);
    atk_object_set_name(gtk_widget_get_accessible(button), title);
    GtkStyleContext *style = gtk_widget_get_style_context(button);
    g_autoptr(GtkCssProvider) accent = gtk_css_provider_new();
    g_autofree char *rule = g_strdup_printf("button { color: #%s; }", color);
    gtk_css_provider_load_from_data(accent, rule, -1, NULL);
    gtk_style_context_add_provider(style, GTK_STYLE_PROVIDER(accent), FUJI_STYLE_PRIORITY);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(button), box);
    gtk_container_add(GTK_CONTAINER(box), preview(id));
    GtkWidget *caption = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(caption), "caption");
    gtk_container_add(GTK_CONTAINER(box), caption);
    GtkWidget *mark = gtk_drawing_area_new();
    gtk_widget_set_size_request(mark, 13, 16);
    g_signal_connect(mark, "draw", G_CALLBACK(swatch), button);
    gtk_container_add(GTK_CONTAINER(caption), mark);
    fuji_label(caption, title, NULL);
    g_hash_table_insert(buttons_by_id, g_strdup(id), button);
    g_signal_connect(button, "realize", G_CALLBACK(pointer), NULL);
    g_signal_connect(button, "clicked", G_CALLBACK(choose), NULL);
    gtk_container_add(GTK_CONTAINER(row), button);
}

static void activate(GtkApplication *app, gpointer data G_GNUC_UNUSED) {
    if (window) {
        gtk_widget_destroy(window);
        return;
    }
    window = fuji_window(app, "Fuji themes", "selector.css");
    buttons_by_id = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    GtkWidget *panel = fuji_panel(window, 10);
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *title = fuji_label(header, "Fuji themes", NULL);
    gtk_widget_set_name(title, "title");
    gtk_box_pack_end(GTK_BOX(header), highlights(), FALSE, FALSE, 0);
    GtkWidget *hint = fuji_label(NULL, "Enter to apply   ·   Esc to close   ·   Tab to switch style", "hint");
    gtk_box_pack_end(GTK_BOX(header), hint, FALSE, FALSE, 14);
    gtk_container_add(GTK_CONTAINER(panel), header);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(scroll), TRUE);
    gtk_widget_set_can_focus(scroll, FALSE);
    gtk_box_pack_start(GTK_BOX(panel), scroll, TRUE, TRUE, 0);
    GtkWidget *cards = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(scroll), cards);
    GtkWidget *strip = NULL;
    g_autoptr(GError) error = NULL;
    g_autoptr(GPtrArray) catalog = fuji_catalog(&error);
    if (!catalog) g_error("%s", error->message);
    for (guint i = 0; i < catalog->len; i++) {
        const FujiTheme *theme = catalog->pdata[i];
        if (i % 6 == 0) strip = row(cards);
        card(strip, theme->id, theme->accent, theme->title);
    }
    fuji_watch_theme(G_OBJECT(window), restyle);
    g_signal_connect(window, "key-press-event", G_CALLBACK(key), NULL);
    gtk_widget_show_all(window);
    if (current) gtk_widget_grab_focus(current);
}

int main(int argc, char **argv) {
    g_set_prgname("fuji-themes");
    art = g_build_filename(g_get_user_config_dir(), "fuji", NULL);
    /* Prepare missing previews during installation, before there is a display. */
    if (argc == 2 && g_str_equal(argv[1], "--cache")) {
        g_autoptr(GError) error = NULL;
        g_autoptr(GPtrArray) catalog = fuji_catalog(&error);
        if (!catalog) {
            g_printerr("%s\n", error->message);
            return 1;
        }
        for (guint i = 0; i < catalog->len; i++) {
            const FujiTheme *theme = catalog->pdata[i];
            g_autoptr(GdkPixbuf) image = thumbnail(theme->id);
            if (!image) g_printerr("Cannot preview %s/views/%s.jpg\n", art, theme->id);
        }
        g_free(art);
        return 0;
    }
    if (argc != 1) return 1;
    g_autoptr(GtkApplication) app = gtk_application_new("local.fuji.Themes", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), 1, argv);
    g_clear_pointer(&buttons_by_id, g_hash_table_unref);
    g_free(art);
    return status;
}
