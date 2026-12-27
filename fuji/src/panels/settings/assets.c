#include <sys/stat.h>
#include "settings.h"

/* Only decode wallpapers that changed. The inode and change time also catch
 * replacements that preserve the original modification time. */
static GdkPixbuf *cached(const char *id, const char *kind, int width, int height, GdkPixbuf **source) {
    g_autofree char *path = fuji_wallpaper(id);
    struct stat info;
    if (stat(path, &info) != 0) return NULL;
    g_autofree char *cache = g_strdup_printf("%s/fuji/%s-%s.rgb", g_get_user_cache_dir(), kind, id);
    g_autofree char *stamp = g_strdup_printf("%lu:%ld:%ld:%dx%d\n", (unsigned long)info.st_ino,
        (long)info.st_ctime, info.st_ctim.tv_nsec, width, height);
    gsize header = strlen(stamp), size = width * height * 3;
    g_autoptr(GMappedFile) saved = g_mapped_file_new(cache, FALSE, NULL);
    if (saved && g_mapped_file_get_length(saved) == header + size &&
        !memcmp(g_mapped_file_get_contents(saved), stamp, header)) {
        g_autoptr(GBytes) bytes = g_mapped_file_get_bytes(saved);
        g_autoptr(GBytes) pixels = g_bytes_new_from_bytes(bytes, header, size);
        return gdk_pixbuf_new_from_bytes(pixels, GDK_COLORSPACE_RGB, FALSE, 8, width, height, width * 3);
    }

    GdkPixbuf *image;
    if (!source) image = gdk_pixbuf_new_from_file_at_size(path, width, height, NULL);
    else {
        /* Share a single JPEG decode between the two 2× crops on a cache miss. */
        if (!*source) *source = gdk_pixbuf_new_from_file_at_scale(path, 1368, -1, TRUE, NULL);
        if (!*source) return NULL;
        int w = gdk_pixbuf_get_width(*source), h = gdk_pixbuf_get_height(*source);
        double scale = MAX((double)width/w, (double)height/h);
        image = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, width, height);
        gdk_pixbuf_scale(*source, image, 0, 0, width, height, (width-w*scale)/2, (height-h*scale)*.4,
                         scale, scale, GDK_INTERP_BILINEAR);
    }
    if (image && gdk_pixbuf_get_n_channels(image) == 3 && gdk_pixbuf_get_rowstride(image) == width * 3 &&
        gdk_pixbuf_get_byte_length(image) == size) {
        g_autofree char *data = g_malloc(header + size);
        memcpy(data, stamp, header);
        memcpy(data + header, gdk_pixbuf_read_pixels(image), size);
        g_file_set_contents_full(cache, data, header + size, G_FILE_SET_CONTENTS_CONSISTENT, 0600, NULL);
    }
    return image;
}

GdkPixbuf *fuji_thumbnail(const char *id) {
    return cached(id, "preview", 320, 180, NULL);
}

GdkPixbuf *fuji_landscape(const char *id) {
    g_autoptr(GdkPixbuf) source = NULL;
    return cached(id, "landscape", 1368, 768, &source);
}

/* The sidebar grows with the text size, while the bar preview takes the remaining width. */
static gboolean draw_banner(GtkWidget *widget, cairo_t *cr, gpointer data G_GNUC_UNUSED) {
    GdkPixbuf *crop = g_object_get_data(G_OBJECT(widget), "crop");
    if (!crop) return FALSE;
    int width = gtk_widget_get_allocated_width(widget), height = gtk_widget_get_allocated_height(widget);
    int w = gdk_pixbuf_get_width(crop), h = gdk_pixbuf_get_height(crop);
    double scale = MAX((double)width / w, (double)height / h);
    cairo_translate(cr, (width - w * scale) / 2, (height - h * scale) / 2);
    cairo_scale(cr, scale, scale);
    gdk_cairo_set_source_pixbuf(cr, crop, 0, 0);
    cairo_paint(cr);
    return TRUE;
}

GtkWidget *settings_banner(int width, int height) {
    GtkWidget *widget = gtk_drawing_area_new();
    gtk_widget_set_size_request(widget, width, height);
    g_signal_connect(widget, "draw", G_CALLBACK(draw_banner), NULL);
    return widget;
}

static void set_image(GtkWidget *widget, GdkPixbuf *crop) {
    if (!widget) return;
    g_object_set_data_full(G_OBJECT(widget), "crop", crop ? g_object_ref(crop) : NULL, g_object_unref);
    gtk_widget_queue_draw(widget);
}

void settings_artwork(const char *id, GtkWidget *sidebar, GtkWidget *strip) {
    g_autoptr(GdkPixbuf) source = NULL;
    g_autoptr(GdkPixbuf) left = cached(id, "sidebar", 404, 202, &source);
    g_autoptr(GdkPixbuf) top = cached(id, "strip", 1368, 120, &source);
    set_image(sidebar, left);
    set_image(strip, top);
}
