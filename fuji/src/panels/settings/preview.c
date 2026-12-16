/* A local, noninteractive desktop sample. It never sends a notification or
 * touches the compositor while the user browses fonts and wallpapers. */
#include "settings.h"

static GtkWidget *canvas;
static const FujiTheme *print;
static FujiFont type;
static GdkPixbuf *landscape, *mountain;
static guint accent;

static void color(cairo_t *cr, guint rgb) {
    cairo_set_source_rgb(cr, (rgb >> 16) / 255., ((rgb >> 8) & 255) / 255., (rgb & 255) / 255.);
}

static void block(cairo_t *cr, int x, int y, int w, int h, guint rgb) {
    color(cr, rgb);
    cairo_rectangle(cr, x, y, w, h);
    cairo_fill(cr);
}

static void tab(cairo_t *cr, int x, int w, guint rgb) {
    color(cr, rgb);
    cairo_move_to(cr, x+6, 7);
    cairo_rel_line_to(cr, w-6, 0);
    cairo_rel_line_to(cr, -6, 24);
    cairo_rel_line_to(cr, 6-w, 0);
    cairo_fill(cr);
}

static void text(cairo_t *cr, int x, int cy, int width, int px, guint rgb,
                 const char *value, gboolean bold, gboolean symbol) {
    g_autoptr(PangoLayout) layout = pango_cairo_create_layout(cr);
    FujiFont font = symbol ? (FujiFont){"Symbols Nerd Font", 100} : type;
    g_autoptr(PangoFontDescription) face = fuji_face(font, px, bold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_MEDIUM);
    pango_layout_set_font_description(layout, face);
    pango_layout_set_text(layout, value, -1);
    pango_layout_set_width(layout, ABS(width) * PANGO_SCALE);
    pango_layout_set_alignment(layout, width > 0 ? PANGO_ALIGN_CENTER : PANGO_ALIGN_LEFT);
    pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_END);
    int h;
    pango_layout_get_pixel_size(layout, NULL, &h);
    color(cr, rgb);
    cairo_move_to(cr, x, cy-h/2);
    pango_cairo_show_layout(cr, layout);
}

static void bar(cairo_t *cr, int w) {
    block(cr, 6, 7, 214, 24, 0x0f0f0f);
    tab(cr, 196, 30, 0x0f0f0f);
    color(cr, accent);
    cairo_arc(cr, 35, 18, 7, 0, 2*G_PI);
    cairo_fill(cr);
    if (mountain) {
        gdk_cairo_set_source_pixbuf(cr, mountain, 13, 5);
        cairo_paint(cr);
    }
    tab(cr, 77, 28, accent);
    for (int i = 0; i < 5; i++) {
        char number[] = {'1'+i, 0};
        text(cr, 81+i*26, 19, 20, 13, i ? 0xaaaaaa : 0x101010, number, FALSE, FALSE);
    }
    tab(cr, 228, 66, 0x0f0f0f);
    text(cr, 234, 19, 54, 14, 0xeeeeee, "󰅶   󰂚", FALSE, TRUE);
    tab(cr, w-309, 303, 0x0f0f0f);
    text(cr, w-303, 19, 117, 14, 0xeeeeee, "󰁹   󰂯   󰕾   󰤨", FALSE, TRUE);
    text(cr, w-190, 19, 91, 13, 0xcccccc, "Tue 15 Dec", FALSE, FALSE);
    tab(cr, w-97, 62, accent);
    text(cr, w-92, 19, 52, 13, 0x101010, "21:35", TRUE, FALSE);
    text(cr, w-36, 19, 26, 13, accent, "󰐥", FALSE, TRUE);
}

static void notification(cairo_t *cr, int w, int h) {
    int width = MAX(254, fuji_pixels(type, 250));
    int x = w-width-13, y = h-126;
    block(cr, x,y,width,113,0x383536);
    block(cr, x+1,y+1,width-2,111,0x101010);
    block(cr, x,y,3,113,accent);
    text(cr, x+10,y+22,28,20,accent,"󰉋",FALSE,TRUE);
    text(cr, x+46,y+19,-92,12,accent,"Files",FALSE,FALSE);
    text(cr, w-95,y+19,55,12,0xaaa6a7,"21:35",FALSE,FALSE);
    text(cr, w-38,y+19,18,14,0xaaa6a7,"×",FALSE,FALSE);
    text(cr, x+46,y+40,54-width,14,0xf0f0f0,"Copy complete",TRUE,FALSE);
    text(cr, x+46,y+60,54-width,13,0xc7c7c7,"12 photos copied to Pictures.",FALSE,FALSE);
    block(cr, x+46,y+77,fuji_pixels(type, 102),25,0x262626);
    text(cr, x+46,y+89,fuji_pixels(type, 102),13,0xf0f0f0,"Open folder",FALSE,FALSE);
}

static gboolean draw(GtkWidget *widget, cairo_t *cr) {
    if (!print) return FALSE;
    int w = gtk_widget_get_allocated_width(widget), h = gtk_widget_get_allocated_height(widget);
    block(cr, 0,0,w,h,0x141414);
    if (landscape) {
        cairo_save(cr);
        cairo_translate(cr, -w*.11, -h*.26);
        double scale = w*.94 / gdk_pixbuf_get_width(landscape);
        cairo_scale(cr, scale, scale);
        gdk_cairo_set_source_pixbuf(cr, landscape, 0, 0);
        cairo_pattern_t *fade = cairo_pattern_create_linear(0,0,gdk_pixbuf_get_width(landscape),0);
        cairo_pattern_add_color_stop_rgba(fade, .75, 1,1,1,1);
        cairo_pattern_add_color_stop_rgba(fade, 1, 1,1,1,0);
        cairo_mask(cr, fade);
        cairo_pattern_destroy(fade);
        cairo_restore(cr);
    }
    bar(cr, w);
    notification(cr, w, h);
    color(cr, 0x363334);
    cairo_set_line_width(cr, 1);
    cairo_rectangle(cr, .5,.5,w-1,h-1);
    cairo_stroke(cr);
    return TRUE;
}

GtkWidget *desktop_preview(void) {
    canvas = gtk_drawing_area_new();
    gtk_widget_set_size_request(canvas, -1, 182);
    atk_object_set_name(gtk_widget_get_accessible(canvas), "Desktop preview");
    g_autofree char *path = g_build_filename(g_get_user_data_dir(), "fuji", "resources", "logos",
                                            "mountain-symbolic.svg", NULL);
    mountain = gdk_pixbuf_new_from_file_at_size(path, 70, 28, NULL);
    g_signal_connect(canvas, "draw", G_CALLBACK(draw), NULL);
    return canvas;
}

void preview_desktop(const FujiTheme *theme, FujiFont font) {
    if (print != theme) {
        print = theme;
        accent = g_ascii_strtoull(print->accent, NULL, 16);
        g_clear_object(&landscape);
        landscape = fuji_landscape(theme->id);
    }
    type = font;
    gtk_widget_queue_draw(canvas);
}
