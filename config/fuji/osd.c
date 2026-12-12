/* A short-lived layer surface. GtkApplication forwards key repeats to the
 * same window; the last key releases the application after 1.4 seconds. */
#include <gtk/gtk.h>
#include <gtk-layer-shell.h>
#include <math.h>

enum control { BRIGHTNESS, VOLUME, MIC };
static enum control mode;
static int level;
static GtkWidget *window;
static guint expiry;
static double tide, initial_tide;
static gint64 tide_start;
static guint tide_tick;

static void color(cairo_t *c, unsigned rgb) {
    cairo_set_source_rgb(c, (rgb >> 16) / 255., ((rgb >> 8) & 255) / 255., (rgb & 255) / 255.);
}

static void polygon(cairo_t *c, unsigned rgb, const double *xy, int count) {
    cairo_move_to(c, xy[0], xy[1]);
    for (int i = 2; i < count; i += 2)
        cairo_line_to(c, xy[i], xy[i + 1]);
    color(c, rgb);
    cairo_fill(c);
}

#define shape(cr, rgb, ...) polygon(cr, rgb, (double[]){__VA_ARGS__}, G_N_ELEMENTS(((double[]){__VA_ARGS__})))

static void disk(cairo_t *c, unsigned rgb, double x, double y, double radius) {
    color(c, rgb);
    cairo_arc(c, x, y, radius, 0, 2 * G_PI);
    cairo_fill(c);
}

static void mountain(cairo_t *c) {
    shape(c, 0x49455c, 0,51, 40,44, 77,48, 108,36, 131,18, 142,18, 161,33,
          194,50, 217,44, 231,45, 262,36, 262,65, 0,65);
    shape(c, 0x8f8aac, 77,48, 108,36, 131,18, 139,18, 137,38, 121,47, 125,41, 94,54);
    shape(c, 0xf0f0f0, 108,36, 131,18, 142,18, 161,33, 145,27, 149,33, 139,25,
          132,32, 133,26, 122,34, 124,30);
    shape(c, 0x272532, 0,39, 33,48, 79,49, 111,57, 141,54, 173,46, 202,51,
          233,45, 262,37, 262,65, 0,65);
    shape(c, 0x131318, 0,43, 24,52, 54,51, 109,60, 143,61, 169,55, 204,56,
          241,49, 262,42, 262,65, 0,65);
}

static void glow(cairo_t *c, unsigned rgb, double x, double y, double radius, double opacity) {
    cairo_pattern_t *falloff = cairo_pattern_create_radial(x,y,0, x,y,radius);
    cairo_pattern_add_color_stop_rgba(falloff, 0, 1,1,1, opacity);
    cairo_pattern_add_color_stop_rgba(falloff, 1, 1,1,1, 0);
    color(c, rgb);
    cairo_mask(c, falloff);
    cairo_pattern_destroy(falloff);
}

static void moon(cairo_t *c, gboolean muted) {
    double y = muted ? 35 : 19;
    glow(c, 0xc0bed4, 177, y, 33, .22);
    disk(c, muted ? 0xac8a8c : 0xd5d3e6, 177, y, 10);
    disk(c, 0xa4a6bd, 88, 12, .8);
    disk(c, 0x898da6, 100, 18, .6);
    disk(c, 0x898da6, 25, 10, .6);
    disk(c, 0xa4a6bd, 238, 15, .8);
    disk(c, 0x898da6, 209, 9, .65);
}

static void boat(cairo_t *c, gboolean muted) {
    cairo_save(c);
    cairo_translate(c, 217, 3.5);
    shape(c, 0x131521, -16,-2, -11,-7, -3,-7, 1,-2, 7,-2, 7,-9, 8,-9, 8,-2);
    shape(c, 0x11131e, -23,-5, -12,-3, 10,-3, 23,-6, 16,0, 8,1, -12,1);
    shape(c, 0x797c9a, -24,-6, -11,-3, 10,-3, 21,-6, 11,-2, -12,-2);
    if (!muted) {
        glow(c, 0xffb768, 7.5, -10, 9, .55);
        shape(c, 0xffcf87, 6,-12, 9,-12, 9,-8, 6,-8);
        shape(c, 0xd4ac7f, 4,4, 12,4, 11,5, 3,5);
        shape(c, 0xa6896c, 7,7, 14,7, 12,8, 6,8);
        shape(c, 0x8e796f, 3,10, 11,10, 10,11, 0,11);
    }
    cairo_restore(c);
}

static void crest(cairo_t *c) {
    cairo_move_to(c, -2,-6);
    cairo_curve_to(c, 21,-12, 28,-42, 52,-39);
    cairo_curve_to(c, 66,-38, 75,-30, 77,-20);
}

static void breaker(cairo_t *c, double p) {
    /* Stretch the curl, but keep the spray round at every volume. */
    cairo_save(c);
    cairo_translate(c, 0, 4 + 3*p);
    cairo_scale(c, 1, MIN(3*p, .16 + .84*p));
    crest(c);
    cairo_curve_to(c, 57,-33, 46,-16, 68,-5);
    cairo_curve_to(c, 85,3, 104,4, 135,-1);
    cairo_curve_to(c, 99,11, 79,4, 52,6);
    cairo_curve_to(c, 26,8, 18,19, -2,24);
    color(c, 0x495677);
    cairo_fill(c);

    cairo_move_to(c, -2,11);
    cairo_curve_to(c, 24,3, 34,-29, 46,-24);
    cairo_curve_to(c, 37,-26, 30,8, -2,16);
    color(c, 0x273250);
    cairo_fill(c);
    cairo_move_to(c, -2,3);
    cairo_curve_to(c, 18,-1, 31,-26, 43,-27);
    cairo_curve_to(c, 26,-17, 24,2, -2,8);
    color(c, 0x97a6c9);
    cairo_fill(c);
    cairo_move_to(c, 44,-19);
    cairo_curve_to(c, 50,-7, 65,3, 86,4);
    cairo_curve_to(c, 64,4, 44,-4, 44,-19);
    color(c, 0x8b9abe);
    cairo_fill(c);

    crest(c);
    cairo_curve_to(c, 71,-26, 68,-25, 70,-18);
    cairo_curve_to(c, 63,-30, 56,-23, 61,-16);
    cairo_curve_to(c, 55,-21, 55,-7, 82,0);
    cairo_curve_to(c, 45,-3, 53,-30, 43,-29);
    cairo_line_to(c, 35,-23);
    cairo_line_to(c, 38,-29);
    cairo_curve_to(c, 20,-11, 14,-8, -2,-6);
    cairo_set_source_rgba(c, .84, .87, .96, MIN(1, .4 + p*1.45));
    cairo_fill(c);
    cairo_restore(c);

    disk(c, 0xe1e6f3, 43, -5-30*p, 1.4*p);
    disk(c, 0xd0d7ed, 27, -3-25*p, 1.6*p);
    disk(c, 0xd0d7ed, 31, -3-28*p, .92*p);
    disk(c, 0xe1e6f3, 72, -3-23*p, 1.2*p);
    disk(c, 0xe1e6f3, 80, -2-17*p, 1.5*p);
    disk(c, 0xd0d7ed, 72, -1-6*p, 1.4*p);
}

static void sea(cairo_t *c, double p, gboolean muted) {
    /* The boat, reflection and breaking wave share a moving waterline. */
    cairo_translate(c, 0, 52 - 11*p);
    static const unsigned ink[] = {0x424863, 0x333b57, 0x262e47, 0x191e30, 0x16192b};
    for (unsigned i = 0; i < G_N_ELEMENTS(ink); ++i) {
        double y = 6*i, shift = 6*i;
        double amp = .15 + (.65 + .18*i)*p;
        cairo_move_to(c, -2,y);
        cairo_curve_to(c, 36,y, 58,y-8*amp, 91,y);
        cairo_curve_to(c, 128-shift,y+10*amp, 140-shift,y-6*amp, 173-shift,y-2*amp);
        cairo_curve_to(c, 202-shift,y+amp, 212-shift,y+6*amp, 237-shift,y-amp);
        cairo_curve_to(c, 245-shift,y-3*amp, 253-shift,y-4*amp, 264,y-3*amp);
        cairo_line_to(c, 264,35);
        cairo_line_to(c, -2,35);
        color(c, ink[i]);
        cairo_fill_preserve(c);
        color(c, i == 0 ? 0x8286a4 : 0x505d80);
        cairo_set_line_width(c, .75);
        cairo_stroke(c);
    }
    unsigned shine = muted ? 0x9b808e : 0xadafcc;
    shape(c, shine, 167,1, 189,1, 185,2, 165,2);
    shape(c, shine, 175,4, 185,4, 182,5, 173,5);
    shape(c, 0x777fa0, 168,8, 189,8, 187,9, 166,9);
    shape(c, 0x777fa0, 175,12, 183,12, 181,13, 174,13);
    boat(c, muted);
    if (p > 0)
        breaker(c, p);
}

static void label(cairo_t *c, int x, const char *font, const char *text, gboolean right) {
    PangoLayout *layout = pango_cairo_create_layout(c);
    PangoFontDescription *face = pango_font_description_from_string(font);
    pango_layout_set_font_description(layout, face);
    pango_layout_set_text(layout, text, -1);
    PangoRectangle box;
    pango_layout_get_pixel_extents(layout, &box, NULL);
    cairo_move_to(c, x - box.x - (right ? box.width : box.width / 2), 95 - box.y - box.height / 2);
    pango_cairo_show_layout(c, layout);
    pango_font_description_free(face);
    g_object_unref(layout);
}

static double fraction(void) {
    return CLAMP(level, 0, 100) / 100.;
}

static gboolean draw(GtkWidget *area G_GNUC_UNUSED, cairo_t *c, gpointer data G_GNUC_UNUSED) {
    double p = fraction();
    gboolean muted = level < 0;
    color(c, muted ? 0x684950 : 0x534f61);
    cairo_paint(c);
    color(c, 0x0f0f0f);
    cairo_rectangle(c, 1, 1, 286, 116);
    cairo_fill(c);

    cairo_save(c);
    cairo_translate(c, 13, 11);
    cairo_rectangle(c, 0, 0, 262, 65);
    cairo_clip(c);
    cairo_pattern_t *sky = cairo_pattern_create_linear(0, 0, 0, 65);
    cairo_pattern_add_color_stop_rgb(sky, 0, .085, .085, .115);
    cairo_pattern_add_color_stop_rgb(sky, 1, .39, .37, .45);
    cairo_set_source(c, sky);
    cairo_paint(c);
    cairo_pattern_destroy(sky);
    if (mode == BRIGHTNESS)
        disk(c, 0xe2b092, 97, 53 - 35 * p, 14);
    else
        moon(c, muted);
    mountain(c);
    if (mode != BRIGHTNESS)
        sea(c, tide, muted);
    cairo_restore(c);

    shape(c, 0x363636, 42,93, 225,93, 224,97, 41,97);
    if (p > 0)
        shape(c, mode == MIC ? 0x8aabac : 0x8f8aac, 42,93, 42+183*p,93, 41+183*p,97, 41,97);
    color(c, muted ? 0xd09a9f : 0xf0f0f0);
    const char *icon = "󰖨";
    if (mode == VOLUME)
        icon = muted ? "󰝟" : level < 34 ? "󰕿" : level < 67 ? "󰖀" : "󰕾";
    else if (mode == MIC)
        icon = muted ? "󰍭" : "󰍬";
    label(c, 21, mode == BRIGHTNESS ? "FiraCode Nerd Font Propo 17px" : "Fuji Status 16px", icon, FALSE);
    char text[16];
    g_snprintf(text, sizeof text, "%d%%", level);
    label(c, 275, "FiraCode Nerd Font Medium 13px", muted ? "Muted" : text, TRUE);
    return TRUE;
}

/* Ease only the water. The rail and number always show the actual level. */
static gboolean move_tide(GtkWidget *area, GdkFrameClock *clock, gpointer data G_GNUC_UNUSED) {
    double elapsed = (gdk_frame_clock_get_frame_time(clock) - tide_start) / 150000.;
    double remaining = CLAMP(1 - elapsed, 0, 1);
    tide = fraction() + (initial_tide - fraction()) * remaining * remaining * remaining;
    gtk_widget_queue_draw(area);
    if (remaining > 0)
        return G_SOURCE_CONTINUE;
    tide_tick = 0;
    return G_SOURCE_REMOVE;
}

static gboolean dismiss(gpointer app) {
    g_application_quit(app);
    return G_SOURCE_REMOVE;
}

static int show(GApplication *app, GApplicationCommandLine *command, gpointer data G_GNUC_UNUSED) {
    g_auto(GStrv) args = g_application_command_line_get_arguments(command, NULL);
    if (g_strv_length(args) != 3)
        return 1;
    enum control previous = mode;
    mode = g_str_equal(args[1], "brightness") ? BRIGHTNESS : g_str_equal(args[1], "mic") ? MIC : VOLUME;
    level = atoi(args[2]);
    if (window && previous == mode && mode != BRIGHTNESS && tide != fraction()) {
        initial_tide = tide;
        tide_start = g_get_monotonic_time();
        if (!tide_tick)
            tide_tick = gtk_widget_add_tick_callback(window, move_tide, NULL, NULL);
    } else {
        tide = fraction();
        if (tide_tick)
            gtk_widget_remove_tick_callback(window, tide_tick);
        tide_tick = 0;
    }
    if (!window) {
        window = gtk_application_window_new(GTK_APPLICATION(app));
        gtk_layer_init_for_window(GTK_WINDOW(window));
        gtk_layer_set_namespace(GTK_WINDOW(window), "fuji-osd");
        gtk_layer_set_layer(GTK_WINDOW(window), GTK_LAYER_SHELL_LAYER_OVERLAY);
        gtk_layer_set_anchor(GTK_WINDOW(window), GTK_LAYER_SHELL_EDGE_BOTTOM, TRUE);
        gtk_layer_set_margin(GTK_WINDOW(window), GTK_LAYER_SHELL_EDGE_BOTTOM, 60);
        gtk_layer_set_keyboard_mode(GTK_WINDOW(window), GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
        gtk_widget_set_size_request(window, 288, 118);
        g_signal_connect(window, "draw", G_CALLBACK(draw), NULL);
        cairo_region_t *empty = cairo_region_create();
        gtk_widget_input_shape_combine_region(window, empty);
        cairo_region_destroy(empty);
        gtk_widget_show(window);
    }
    gtk_widget_queue_draw(window);
    if (expiry)
        g_source_remove(expiry);
    expiry = g_timeout_add(1400, dismiss, app);
    return 0;
}

int main(int argc, char **argv) {
    g_autoptr(GtkApplication) app = gtk_application_new("local.fuji.Osd", G_APPLICATION_HANDLES_COMMAND_LINE);
    g_signal_connect(app, "command-line", G_CALLBACK(show), NULL);
    return g_application_run(G_APPLICATION(app), argc, argv);
}
