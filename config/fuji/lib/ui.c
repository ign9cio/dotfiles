#include <sys/stat.h>
#include "ui.h"

static gboolean escape(GtkWidget *window, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    if (event->keyval != GDK_KEY_Escape) return FALSE;
    gtk_window_close(GTK_WINDOW(window));
    return TRUE;
}

static char *resource_text(const char *name) {
    g_autofree char *path = g_build_filename(g_get_user_config_dir(), "fuji", name, NULL);
    char *text = NULL;
    if (!g_file_get_contents(path, &text, NULL, NULL)) g_error("Cannot read %s", path);
    return text;
}

/* A desktop entry can refer to a missing icon, or to a deleted image file. */
GdkPixbuf *fuji_icon(GIcon *icon, int size) {
    if (!icon) return NULL;
    g_autoptr(GtkIconInfo) info = gtk_icon_theme_lookup_by_gicon(
        gtk_icon_theme_get_default(), icon, size, GTK_ICON_LOOKUP_FORCE_SIZE);
    return info ? gtk_icon_info_load_icon(info, NULL) : NULL;
}

/* GTK gives a newly mapped window a focus target even before navigation. */
static void reset_focus(GtkWidget *window) {
    gtk_style_context_remove_class(gtk_widget_get_style_context(window), "keyboard");
}

static gboolean keyboard(GtkWidget *window, GdkEventKey *event, gpointer unused G_GNUC_UNUSED) {
    switch (event->keyval) {
    case GDK_KEY_Tab: case GDK_KEY_ISO_Left_Tab:
    case GDK_KEY_Down: case GDK_KEY_Up: case GDK_KEY_Left: case GDK_KEY_Right:
    case GDK_KEY_Home: case GDK_KEY_End: case GDK_KEY_Page_Up: case GDK_KEY_Page_Down:
        gtk_style_context_add_class(gtk_widget_get_style_context(window), "keyboard");
    }
    return FALSE;
}

void fuji_keyboard_focus(GtkWidget *window) {
    g_signal_connect(window, "map", G_CALLBACK(reset_focus), NULL);
    g_signal_connect(window, "key-press-event", G_CALLBACK(keyboard), NULL);
}

GtkWidget *fuji_window(GtkApplication *app, const char *title, const char *stylesheet) {
    GtkWidget *window = gtk_application_window_new(app);
    fuji_keyboard_focus(window);
    gtk_window_set_title(GTK_WINDOW(window), title);
    gtk_window_set_decorated(GTK_WINDOW(window), FALSE);
    g_signal_connect(window, "key-press-event", G_CALLBACK(escape), NULL);
    g_autofree char *base = resource_text("lib/base.css");
    g_autofree char *client = resource_text(stylesheet);
    g_object_set_data_full(G_OBJECT(window), "sheet", g_strconcat(base, "\n", client, NULL), g_free);
    GtkCssProvider *css = gtk_css_provider_new();
    g_object_set_data_full(G_OBJECT(window), "css", css, g_object_unref);
    gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(window), GTK_STYLE_PROVIDER(css),
                                              FUJI_STYLE_PRIORITY);
    return window;
}

void fuji_style(GtkWidget *window, const FujiTheme *theme) {
    const char *sheet = g_object_get_data(G_OBJECT(window), "sheet");
    GtkCssProvider *css = g_object_get_data(G_OBJECT(window), "css");
    g_autofree char *rules = g_strdup_printf("@define-color accent #%s;\n%s", theme->accent, sheet);
    gtk_css_provider_load_from_data(css, rules, -1, NULL);
}

GtkWidget *fuji_panel(GtkWidget *window, int spacing) {
    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, spacing);
    gtk_widget_set_name(panel, "panel");
    gtk_container_add(GTK_CONTAINER(window), panel);
    return panel;
}

GtkWidget *fuji_label(GtkWidget *box, const char *text, const char *style) {
    GtkWidget *widget = gtk_label_new(text);
    if (style) gtk_style_context_add_class(gtk_widget_get_style_context(widget), style);
    if (box) {
        gtk_label_set_xalign(GTK_LABEL(widget), 0);
        gtk_container_add(GTK_CONTAINER(box), widget);
    }
    return widget;
}

/* Only decode wallpapers that changed. The inode and change time also catch
 * replacements that preserve the original modification time. */
GdkPixbuf *fuji_thumbnail(const char *id) {
    const int width = 2 * PREVIEW_WIDTH, height = 2 * PREVIEW_HEIGHT;
    g_autofree char *path = g_strdup_printf("%s/fuji/views/%s.jpg", g_get_user_config_dir(), id);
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

void fuji_banner(GtkWidget *image, GdkPixbuf *source, int width, int height) {
    if (!source) { gtk_image_clear(GTK_IMAGE(image)); return; }
    width *= 2;
    height *= 2;
    int w = gdk_pixbuf_get_width(source), h = gdk_pixbuf_get_height(source);
    double scale = MAX((double)width/w, (double)height/h);
    g_autoptr(GdkPixbuf) crop = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, width, height);
    gdk_pixbuf_scale(source, crop, 0, 0, width, height, (width-w*scale)/2, (height-h*scale)*.4,
                     scale, scale, GDK_INTERP_BILINEAR);
    cairo_surface_t *surface = gdk_cairo_surface_create_from_pixbuf(crop, 2, NULL);
    gtk_image_set_from_surface(GTK_IMAGE(image), surface);
    cairo_surface_destroy(surface);
}
