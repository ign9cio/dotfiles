/* The fuji script handles style changes and wallpaper choices independently. */
#include <gtk/gtk.h>
#include <gtk-layer-shell.h>
#include <stdio.h>
#include <sys/stat.h>

/* Override the global Mountain widget rules only in this layer surface. */
#define SHEET_PRIORITY (GTK_STYLE_PROVIDER_PRIORITY_USER + 1)

static GtkWidget *window, *current, *solid, *inlay;
static const char *selection, *season, *highlight;
static char *art;

static void choose(GtkWidget *button, gpointer data G_GNUC_UNUSED) {
    g_print("theme %s\n", gtk_widget_get_name(button));
    gtk_widget_destroy(window);
}

static void change_highlight(GtkToggleButton *button, gpointer data G_GNUC_UNUSED) {
    if (!gtk_toggle_button_get_active(button)) return;
    GtkStyleContext *style = gtk_widget_get_style_context(window);
    gtk_style_context_remove_class(style, highlight);
    highlight = gtk_widget_get_name(GTK_WIDGET(button));
    gtk_style_context_add_class(style, highlight);
    g_print("highlight %s\n", highlight);
    fflush(stdout);
}

static gboolean key(GtkWidget *widget, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    switch (event->keyval) {
        case GDK_KEY_Escape:
            gtk_widget_destroy(widget);
            return TRUE;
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

static gboolean outside(GtkWidget *widget, GdkEventButton *event, gpointer panel) {
    int x, y;
    gtk_widget_translate_coordinates(widget, panel, event->x, event->y, &x, &y);
    if (x < 0 || y < 0 || x >= gtk_widget_get_allocated_width(panel) ||
        y >= gtk_widget_get_allocated_height(panel))
        gtk_widget_destroy(widget);
    return FALSE;
}

static GtkWidget *label(const char *text, const char *style) {
    GtkWidget *w = gtk_label_new(text);
    if (style)
        gtk_style_context_add_class(gtk_widget_get_style_context(w), style);
    return w;
}

static GtkWidget *row(GtkWidget *panel) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_set_homogeneous(GTK_BOX(box), TRUE);
    gtk_container_add(GTK_CONTAINER(panel), box);
    return box;
}

/* Only decode wallpapers that changed. The inode and change time also catch
 * replacements that preserve the original modification time. */
static GdkPixbuf *thumbnail(const char *id, int width, int height) {
    g_autofree char *path = g_strdup_printf("%s/views/%s.jpg", art, id);
    struct stat source;
    if (stat(path, &source) != 0) return NULL;
    g_autofree char *cache = g_strdup_printf("%s/fuji/preview-%s.png", g_get_user_cache_dir(), id);
    g_autofree char *stamp = g_strdup_printf("%lu:%ld:%ld:%dx%d", (unsigned long)source.st_ino,
        (long)source.st_ctime, source.st_ctim.tv_nsec, width, height);
    g_autoptr(GdkPixbuf) saved = gdk_pixbuf_new_from_file(cache, NULL);
    if (saved && g_strcmp0(gdk_pixbuf_get_option(saved, "tEXt::Source"), stamp) == 0)
        return g_steal_pointer(&saved);

    GdkPixbuf *image = gdk_pixbuf_new_from_file_at_size(path, width, height, NULL);
    if (image)
        gdk_pixbuf_save(image, cache, "png", NULL, "tEXt::Source", stamp, NULL);
    return image;
}

static GtkWidget *preview(const char *id, int width) {
    int height = (width * 9 + 8) / 16;
    g_autoptr(GdkPixbuf) image = thumbnail(id, 2 * width, 2 * height);
    GtkWidget *picture = gtk_image_new();
    gtk_widget_set_size_request(picture, width, height);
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

/* Leave keyboard focus on the wallpaper while previewing the highlight. */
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
    gtk_style_context_add_provider(gtk_widget_get_style_context(box), GTK_STYLE_PROVIDER(css), SHEET_PRIORITY);
    g_signal_connect_object(window, "set-focus", G_CALLBACK(focus_color), css, 0);
    solid = gtk_radio_button_new_with_label(NULL, "Solid");
    inlay = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(solid), "Inlay");
    gtk_widget_set_name(solid, "solid");
    gtk_widget_set_name(inlay, "inlay");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(inlay), g_str_equal(highlight, "inlay"));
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

static void card(GtkWidget *row, const char *id, const char *color, const char *title,
                 const char *detail, GtkWidget *picture) {
    GtkWidget *button = gtk_button_new();
    gtk_widget_set_name(button, id);
    atk_object_set_name(gtk_widget_get_accessible(button), title);
    GtkStyleContext *style = gtk_widget_get_style_context(button);
    g_autoptr(GtkCssProvider) accent = gtk_css_provider_new();
    g_autofree char *rule = g_strdup_printf("button { color: #%s; }", color);
    gtk_css_provider_load_from_data(accent, rule, -1, NULL);
    gtk_style_context_add_provider(style, GTK_STYLE_PROVIDER(accent), SHEET_PRIORITY);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(button), box);
    if (picture)
        gtk_container_add(GTK_CONTAINER(box), picture);
    else
        gtk_style_context_add_class(style, "mode");
    GtkWidget *caption = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(caption), "caption");
    gtk_container_add(GTK_CONTAINER(box), caption);
    GtkWidget *mark = gtk_drawing_area_new();
    gtk_widget_set_size_request(mark, 13, 16);
    g_signal_connect(mark, "draw", G_CALLBACK(swatch), button);
    gtk_container_add(GTK_CONTAINER(caption), mark);
    gtk_container_add(GTK_CONTAINER(caption), label(title, NULL));
    if (detail)
        gtk_container_add(GTK_CONTAINER(caption), label(detail, "hint"));
    if (g_str_equal(selection, id)) current = button;
    g_signal_connect(button, "realize", G_CALLBACK(pointer), NULL);
    g_signal_connect(button, "clicked", G_CALLBACK(choose), NULL);
    gtk_container_add(GTK_CONTAINER(row), button);
}

static void activate(GtkApplication *app, gpointer data G_GNUC_UNUSED) {
    if (window) {
        gtk_widget_destroy(window);
        return;
    }
    window = gtk_application_window_new(app);
    gtk_style_context_add_class(gtk_widget_get_style_context(window), highlight);
    GtkWindow *win = GTK_WINDOW(window);
    gtk_layer_init_for_window(win);
    gtk_layer_set_namespace(win, "fuji-themes");
    gtk_layer_set_layer(win, GTK_LAYER_SHELL_LAYER_OVERLAY);
    gtk_layer_set_keyboard_mode(win, GTK_LAYER_SHELL_KEYBOARD_MODE_EXCLUSIVE);
    for (int edge = 0; edge < GTK_LAYER_SHELL_EDGE_ENTRY_NUMBER; ++edge)
        gtk_layer_set_anchor(win, edge, TRUE);
    gtk_widget_set_visual(window, gdk_screen_get_rgba_visual(gtk_widget_get_screen(window)));
    g_autoptr(GtkCssProvider) css = gtk_css_provider_new();
    g_autofree char *path = g_build_filename(art, "selector.css", NULL);
    gtk_css_provider_load_from_path(css, path, NULL);
    gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(window), GTK_STYLE_PROVIDER(css), SHEET_PRIORITY);

    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_name(panel, "panel");
    gtk_widget_set_halign(panel, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(panel, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(window), panel);
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *title = label("Fuji themes", NULL);
    gtk_widget_set_name(title, "title");
    gtk_container_add(GTK_CONTAINER(header), title);
    gtk_box_pack_end(GTK_BOX(header), highlights(), FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(header), label("Enter to apply theme   ·   Esc to close   ·   Tab to switch style", "hint"), FALSE, FALSE, 14);
    gtk_container_add(GTK_CONTAINER(panel), header);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(scroll), TRUE);
    gtk_widget_set_can_focus(scroll, FALSE);
    gtk_container_add(GTK_CONTAINER(panel), scroll);
    GtkWidget *cards = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(scroll), cards);
    GtkWidget *modes = row(cards);
    GtkWidget *views = row(cards);
    GtkWidget *seasons = row(cards);
    GtkWidget *studies = NULL;
    unsigned study_count = 0;
    card(modes, "views", "8f8aac", "Five Views", "· By workspace", NULL);
    g_autofree char *catalog = g_build_filename(art, "themes", NULL);
    g_autofree char *contents = NULL;
    if (!g_file_get_contents(catalog, &contents, NULL, NULL))
        g_error("Missing theme catalog: %s", catalog);
    g_auto(GStrv) lines = g_strsplit(contents, "\n", -1);
    for (char **line = lines; *line; ++line) {
        /* ID, accent, collection, Rofi crop, display title. */
        g_auto(GStrv) item = g_strsplit(*line, " ", 5);
        if (g_strv_length(item) != 5) continue;
        if (g_str_equal(item[0], season)) {
            g_autofree char *detail = g_strdup_printf("· %s in Japan", item[4]);
            card(modes, "seasonal", item[1], "Seasonal", detail, NULL);
        }
        GtkWidget *strip = views;
        if (g_str_equal(item[2], "season")) {
            strip = seasons;
        } else if (g_str_equal(item[2], "study")) {
            if (!studies) {
                GtkWidget *heading = label("Mountain studies", "hint");
                gtk_widget_set_halign(heading, GTK_ALIGN_START);
                gtk_container_add(GTK_CONTAINER(cards), heading);
            }
            if (study_count++ % 4 == 0) studies = row(cards);
            strip = studies;
        }
        card(strip, item[0], item[1], item[4], NULL, preview(item[0], strip == views ? 144 : 183));
    }
    gtk_widget_add_events(window, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(window, "button-press-event", G_CALLBACK(outside), panel);
    g_signal_connect(window, "key-press-event", G_CALLBACK(key), NULL);
    gtk_widget_show_all(window);
    if (current) gtk_widget_grab_focus(current);
}

int main(int argc, char **argv) {
    if (argc != 4) return 1;
    selection = argv[1];
    season = argv[2];
    highlight = argv[3];
    art = g_build_filename(g_get_user_config_dir(), "fuji", NULL);
    g_autoptr(GtkApplication) app = gtk_application_new("local.fuji.Themes", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), 1, argv);
    g_free(art);
    return status;
}
