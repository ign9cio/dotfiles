#include "clip.h"
#include "ui.h"

static void classify(Clip *clip, const char *s) {
    clip->type = "Plain text";
    clip->icon = "󰊄";
    if (g_str_equal(clip->mime, "text/uri-list") || g_str_has_prefix(s, "file:///") ||
        (!strchr(s, '\n') && (s[0] == '/' || g_str_has_prefix(s, "~/")))) {
        clip->type = "Path";
        clip->icon = "󰉋";
    } else if (!strpbrk(s, " \r\n\t") && (g_str_has_prefix(s, "https://") || g_str_has_prefix(s, "http://"))) {
        clip->type = "Web link";
        clip->icon = "";
    } else if (s[0] == '#' && strlen(s) == 7 && strspn(s + 1, "0123456789abcdefABCDEF") == 6) {
        clip->type = "Color";
        clip->icon = "󰏘";
    } else if (g_str_has_prefix(s, "def ") || (g_str_has_prefix(s, "from ") && strstr(s, " import ")) ||
               g_str_has_prefix(s, "import ") || (g_str_has_prefix(s, "class ") && strchr(s, ':')) ||
               g_str_has_prefix(s, "#!/usr/bin/env python")) {
        clip->type = "Python";
        clip->icon = "󰅩";
    } else if (g_str_has_prefix(s, "#include ") || g_str_has_prefix(s, "function ") ||
               g_str_has_prefix(s, "const ") || (strchr(s, '\n') && strstr(s, " {") && strchr(s, '}'))) {
        clip->type = "Code";
        clip->icon = "󰅩";
    } else if (g_regex_match_simple("^(\\$ |#!.*/(ba|z)?sh|"
                                    "(git|make|ls|cd|sudo|pacman|npm|cargo|python3?|curl|systemctl|hyprctl|fuji) )",
                                    s, 0, 0)) {
        clip->type = "Shell command";
        clip->icon = "";
    }
}

Clip *clip_new(const char *mime, GBytes *bytes) {
    gsize n;
    const char *data = g_bytes_get_data(bytes, &n);
    gboolean image = g_str_has_prefix(mime, "image/");
    if (!n || (!image && !g_utf8_validate(data, n, NULL))) return NULL;
    Clip *clip = g_new0(Clip, 1);
    clip->mime = g_strdup(mime);
    if (image) {
        clip->bytes = g_bytes_ref(bytes);
        clip->type = g_str_equal(mime, "image/png") ? "PNG image" : "JPEG image";
        clip->icon = "󰋩";
        g_autofree char *size = g_format_size(n);
        clip->summary = g_strdup_printf("%s  ·  %s", clip->type, size);
        clip->search = g_utf8_casefold(clip->summary, -1);
    } else {
        char *s = g_strndup(data, n);
        clip->bytes = g_bytes_new_take(s, n);
        classify(clip, s);
        clip->summary = g_utf8_substring(s, 0, MIN(120, g_utf8_strlen(s, n)));
        g_strstrip(clip->summary);
        clip->summary[strcspn(clip->summary, "\n\r")] = '\0';
        g_strdelimit(clip->summary, "\t", ' ');
        if (!*clip->summary) {
            g_free(clip->summary);
            clip->summary = g_strdup("Whitespace");
        }
        clip->search = g_utf8_casefold(s, n);
    }
    return clip;
}

/* One screen of thumbnails, including expanded views. Each is at most
 * 716 × 280 × 4 bytes. Never keep an image after its history entry goes. */
typedef struct {
    GBytes *bytes;
    int width;
    GdkPixbuf *pixels;
    char *info;
} Preview;

static Preview recent[5];

static void forget(Preview *item) {
    g_clear_pointer(&item->bytes, g_bytes_unref);
    g_clear_object(&item->pixels);
    g_clear_pointer(&item->info, g_free);
}

void clip_free(Clip *clip) {
    for (guint i = 0; i < G_N_ELEMENTS(recent); i++)
        if (recent[i].bytes == clip->bytes) forget(&recent[i]);
    g_bytes_unref(clip->bytes);
    g_free(clip->summary);
    g_free(clip->search);
    g_free(clip->mime);
    g_free(clip);
}

static GtkWidget *caption(GtkWidget *box, const char *text, const char *style) {
    GtkWidget *label = fuji_label(box, text, style);
    gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
    gtk_label_set_line_wrap_mode(GTK_LABEL(label), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(label), 1);
    gtk_label_set_xalign(GTK_LABEL(label), .5);
    gtk_label_set_justify(GTK_LABEL(label), GTK_JUSTIFY_CENTER);
    return label;
}

static gboolean swatch(GtkWidget *widget, cairo_t *cr, gpointer data) {
    const char *text = data;
    GdkRGBA color;
    gdk_rgba_parse(&color, text);
    gdk_cairo_set_source_rgba(cr, &color);
    cairo_paint(cr);
    double ink = color.red * .299 + color.green * .587 + color.blue * .114 > .53 ? .06 : .97;
    cairo_set_source_rgb(cr, ink, ink, ink);
    g_autoptr(PangoLayout) layout = gtk_widget_create_pango_layout(widget, text);
    g_autoptr(PangoFontDescription) font = pango_font_description_from_string("FiraCode Nerd Font Propo Bold 23px");
    pango_layout_set_font_description(layout, font);
    int w, h;
    pango_layout_get_pixel_size(layout, &w, &h);
    cairo_move_to(cr, (gtk_widget_get_allocated_width(widget) - w) / 2, (gtk_widget_get_allocated_height(widget) - h) / 2);
    pango_cairo_show_layout(cr, layout);
    return TRUE;
}

static void sized(GdkPixbufLoader *loader, int w, int h, int *dimensions) {
    dimensions[0] = w;
    dimensions[1] = h;
    double scale = MIN(1., MIN((double)dimensions[2] / w, 280. / h));
    gdk_pixbuf_loader_set_size(loader, MAX(1, (int)(w * scale)), MAX(1, (int)(h * scale)));
}

typedef struct {
    GBytes *bytes;
    char *mime;
    int dimensions[3];
    GWeakRef picture, metadata;
} Image;

static void free_image(gpointer data) {
    Image *image = data;
    g_bytes_unref(image->bytes);
    g_free(image->mime);
    g_weak_ref_clear(&image->picture);
    g_weak_ref_clear(&image->metadata);
    g_free(image);
}

static void decode(GTask *task, gpointer source G_GNUC_UNUSED, gpointer data, GCancellable *cancel) {
    Image *image = data;
    g_autoptr(GdkPixbufLoader) loader = gdk_pixbuf_loader_new_with_mime_type(image->mime, NULL);
    if (loader) {
        g_signal_connect(loader, "size-prepared", G_CALLBACK(sized), image->dimensions);
        gsize len;
        const guint8 *buf = g_bytes_get_data(image->bytes, &len);
        gsize i = 0;
        while (i < len && !g_cancellable_is_cancelled(cancel)) {
            gsize n = MIN(32768, len - i);
            if (!gdk_pixbuf_loader_write(loader, buf + i, n, NULL) ||
                (gint64)image->dimensions[0] * image->dimensions[1] > 64000000) break;
            i += n;
        }
        if (gdk_pixbuf_loader_close(loader, NULL) && i == len && gdk_pixbuf_loader_get_pixbuf(loader)) {
            g_task_return_pointer(task, g_object_ref(gdk_pixbuf_loader_get_pixbuf(loader)), g_object_unref);
            return;
        }
    }
    g_task_return_pointer(task, NULL, NULL);
}

static void decoded(GObject *source G_GNUC_UNUSED, GAsyncResult *result, gpointer data G_GNUC_UNUSED) {
    Image *image = g_task_get_task_data(G_TASK(result));
    g_autoptr(GtkImage) picture = g_weak_ref_get(&image->picture);
    g_autoptr(GtkLabel) meta = g_weak_ref_get(&image->metadata);
    g_autoptr(GdkPixbuf) pixbuf = g_task_propagate_pointer(G_TASK(result), NULL);
    if (!picture || !meta) return;
    if (!pixbuf) {
        gtk_label_set_text(meta, "Preview unavailable");
        return;
    }
    gtk_image_set_from_pixbuf(picture, pixbuf);
    g_autofree char *size = g_format_size(g_bytes_get_size(image->bytes));
    g_autofree char *info = g_strdup_printf("%d × %d  ·  %s", image->dimensions[0], image->dimensions[1], size);
    gtk_label_set_text(meta, info);
    if (gdk_pixbuf_get_byte_length(pixbuf) > 716 * 280 * 4) return;
    forget(&recent[G_N_ELEMENTS(recent)-1]);
    memmove(recent + 1, recent, sizeof(recent) - sizeof(Preview));
    recent[0] = (Preview){g_bytes_ref(image->bytes), image->dimensions[2],
                          g_steal_pointer(&pixbuf), g_steal_pointer(&info)};
}

static void show_image(GtkWidget *box, GtkWidget *meta, Clip *clip, int width) {
    GtkWidget *picture = gtk_image_new();
    gtk_container_add(GTK_CONTAINER(box), picture);
    for (guint i = 0; i < G_N_ELEMENTS(recent); i++) {
        Preview hit = recent[i];
        if (hit.bytes != clip->bytes || hit.width != width) continue;
        memmove(recent + 1, recent, i * sizeof(Preview));
        recent[0] = hit;
        gtk_image_set_from_pixbuf(GTK_IMAGE(picture), hit.pixels);
        gtk_label_set_text(GTK_LABEL(meta), hit.info);
        return;
    }
    Image *image = g_new0(Image, 1);
    image->bytes = g_bytes_ref(clip->bytes);
    image->mime = g_strdup(clip->mime);
    image->dimensions[2] = width;
    g_weak_ref_init(&image->picture, picture);
    g_weak_ref_init(&image->metadata, meta);
    g_autoptr(GCancellable) cancel = g_cancellable_new();
    g_signal_connect_object(picture, "destroy", G_CALLBACK(g_cancellable_cancel), cancel, G_CONNECT_SWAPPED);
    g_autoptr(GTask) task = g_task_new(NULL, cancel, decoded, NULL);
    g_task_set_task_data(task, image, free_image);
    g_task_run_in_thread(task, decode);
}

static void show_text(GtkWidget *body, const char *s, gboolean code, const char *accent) {
    GtkWidget *view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_pixels_below_lines(GTK_TEXT_VIEW(view), 4);
    gtk_widget_set_can_focus(view, FALSE);
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    /* Avoid feeding megabytes of unbroken text to Pango on each keypress. */
    g_autofree char *sample = g_utf8_substring(s, 0, MIN(16384, g_utf8_strlen(s, -1)));
    gtk_text_buffer_set_text(buffer, sample, -1);
    if (s[strlen(sample)]) gtk_text_buffer_insert_at_cursor(buffer, "\n…", -1);
    if (code) {
        GtkTextTag *tag = gtk_text_buffer_create_tag(buffer, NULL, "weight", PANGO_WEIGHT_BOLD,
                                                     "foreground", accent, NULL);
        g_autoptr(GRegex) re = g_regex_new("\\b(def|class|return|from|import|if|else|for|in|while|"
                                          "const|function|let|var|int|void|static|char|true|false)\\b", 0, 0, NULL);
        g_autoptr(GMatchInfo) match = NULL;
        g_regex_match(re, sample, 0, &match);
        int last = 0, offset = 0;
        while (g_match_info_matches(match)) {
            int a, b;
            g_match_info_fetch_pos(match, 0, &a, &b);
            offset += g_utf8_strlen(sample + last, a - last);
            GtkTextIter start, end;
            gtk_text_buffer_get_iter_at_offset(buffer, &start, offset);
            gtk_text_buffer_get_iter_at_offset(buffer, &end, offset + b - a);
            gtk_text_buffer_apply_tag(buffer, tag, &start, &end);
            last = a;
            g_match_info_next(match, NULL);
        }
    }
    gtk_container_add(GTK_CONTAINER(body), view);
}

GtkWidget *clip_preview(Clip *clip, gboolean expanded, const char *accent) {
    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_name(panel, "preview");
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_can_focus(scroll, FALSE);
    gtk_box_pack_start(GTK_BOX(panel), scroll, TRUE, TRUE, 0);
    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_set_valign(body, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(scroll), body);
    GtkWidget *title = fuji_label(panel, clip ? clip->type : "Clipboard", "preview-title");
    GtkWidget *meta = fuji_label(panel, "", "meta");
    gtk_label_set_ellipsize(GTK_LABEL(meta), PANGO_ELLIPSIZE_END);
    gtk_label_set_max_width_chars(GTK_LABEL(meta), 1);
    if (!clip) {
        caption(body, "󰅍", "symbol");
        caption(body, "No matching items", "muted");
        return panel;
    }
    if (g_str_has_prefix(clip->mime, "image/")) {
        show_image(body, meta, clip, expanded ? 716 : 240);
        return panel;
    }
    const char *s = g_bytes_get_data(clip->bytes, NULL);
    long chars = g_utf8_strlen(s, -1);
    g_autofree char *info = NULL;
    gtk_container_set_border_width(GTK_CONTAINER(body), 16);
    if (g_str_equal(clip->type, "Color")) {
        guint rgb = strtoul(s + 1, NULL, 16);
        int r = rgb >> 16, g = (rgb >> 8) & 255, b = rgb & 255;
        GtkWidget *color = gtk_drawing_area_new();
        gtk_widget_set_size_request(color, -1, 275);
        gtk_container_set_border_width(GTK_CONTAINER(body), 0);
        gtk_container_add(GTK_CONTAINER(body), color);
        g_object_set_data_full(G_OBJECT(color), "hex", g_strdup(s), g_free);
        g_signal_connect(color, "draw", G_CALLBACK(swatch), g_object_get_data(G_OBJECT(color), "hex"));
        info = g_strdup_printf("RGB  %d, %d, %d", r, g, b);
    } else if (g_str_equal(clip->type, "Web link") && chars <= 4096) {
        g_autoptr(GUri) url = g_uri_parse(s, G_URI_FLAGS_NONE, NULL);
        caption(body, clip->icon, "symbol");
        if (url && g_uri_get_host(url)) caption(body, g_uri_get_host(url), "strong");
        caption(body, s, "muted");
        info = g_strdup_printf("%s  ·  %ld characters", g_str_has_prefix(s, "https:") ? "HTTPS" : "HTTP", chars);
    } else if (g_str_equal(clip->type, "Path") && chars <= 4096) {
        g_auto(GStrv) paths = g_uri_list_extract_uris(s);
        const char *first = paths[0] ? paths[0] : s;
        g_autofree char *file = g_filename_from_uri(first, NULL, NULL);
        g_autofree char *display = file ? g_filename_display_name(file) : g_strdup(first);
        g_autofree char *name = g_path_get_basename(display);
        g_autofree char *mime = g_content_type_guess(name, NULL, 0, NULL);
        g_autoptr(GIcon) icon = g_str_equal(mime, "application/octet-stream") ?
            g_themed_icon_new("folder") : g_content_type_get_icon(mime);
        g_autoptr(GdkPixbuf) image = fuji_icon(icon, 64);
        gtk_container_add(GTK_CONTAINER(body), gtk_image_new_from_pixbuf(image));
        caption(body, name, "strong");
        caption(body, s, "muted");
        info = g_path_get_dirname(display);
    } else if (g_str_equal(clip->type, "Shell command") && chars <= 256 && !strchr(s, '\n')) {
        caption(body, clip->icon, "symbol");
        caption(body, s, NULL);
        if (clip->pinned) caption(body, "󰐃  Pinned", "pinned");
        info = g_strdup_printf("1 line  ·  %ld characters", chars);
    } else {
        int lines = 1, words = 0;
        gboolean space = TRUE;
        for (const char *p = s; *p; p = g_utf8_next_char(p)) {
            gboolean gap = g_unichar_isspace(g_utf8_get_char(p));
            if (space && !gap) words++;
            space = gap;
            if (*p == '\n') lines++;
        }
        gboolean code = !g_str_equal(clip->type, "Plain text");
        gtk_widget_set_valign(body, GTK_ALIGN_START);
        show_text(body, s, code, accent);
        info = g_strdup_printf("%d %s  ·  %ld characters", code ? lines : words, code ? "lines" : "words", chars);
    }
    gtk_label_set_text(GTK_LABEL(meta), info);
    gtk_label_set_ellipsize(GTK_LABEL(title), PANGO_ELLIPSIZE_END);
    return panel;
}
