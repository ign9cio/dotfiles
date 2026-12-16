#include <sys/stat.h>
#include "settings.h"

/* Only decode wallpapers that changed. The inode and change time also catch
 * replacements that preserve the original modification time. */
static GdkPixbuf *cached(const char *id, const char *kind, int width, int height, GdkPixbuf **source) {
    g_autofree char *path = g_strdup_printf("%s/fuji/views/%s.jpg", g_get_user_config_dir(), id);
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

static void set_image(GtkWidget *image, GdkPixbuf *crop) {
    if (!image) return;
    if (!crop) { gtk_image_clear(GTK_IMAGE(image)); return; }
    cairo_surface_t *surface = gdk_cairo_surface_create_from_pixbuf(crop, 2, NULL);
    gtk_image_set_from_surface(GTK_IMAGE(image), surface);
    cairo_surface_destroy(surface);
}

void settings_artwork(const char *id, GtkWidget *sidebar, GtkWidget *strip) {
    g_autoptr(GdkPixbuf) source = NULL;
    g_autoptr(GdkPixbuf) left = cached(id, "sidebar", 404, 202, &source);
    g_autoptr(GdkPixbuf) top = cached(id, "strip", 1368, 120, &source);
    set_image(sidebar, left);
    set_image(strip, top);
}
