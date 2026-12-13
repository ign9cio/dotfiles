/* A short-lived layer surface. GtkApplication forwards key repeats to the
 * same window; the last key releases the application after 1.4 seconds. */
#include <gtk/gtk.h>
#include <gtk-layer-shell.h>
#include <math.h>

enum control { BRIGHTNESS, VOLUME, MIC };
enum landscape {
    DAWN, CEDAR, CROSSING, OFFSHORE, SNOW, SPRING, SUMMER, AUTUMN, WINTER,
    SUMI, UNDERTOW, LAST_TRAIN, GARDEN, CONTOUR, AFTER_HOURS, SNOW_LINE, GINKGO
};

/* Painting colors, from the darkest silhouette to the brightest light.
 * The meter and the lit face of Fuji use the accent from the theme catalog. */
static const struct scene {
    const char *id;
    unsigned ink, sky, horizon, light;
} scenes[] = {
    [DAWN]     = { "1",      0x211a30, 0x564364, 0xea9498, 0xffd5ad },
    [CEDAR]    = { "2",      0x10232a, 0x2b515c, 0xa2c9b8, 0xf9efc8 },
    [CROSSING] = { "3",      0x291d28, 0x73404a, 0xf2ac5b, 0xffe4a0 },
    [OFFSHORE] = { "4",      0x101625, 0x1f2943, 0x8895b5, 0xc7d5eb },
    [SNOW]     = { "5",      0x191a2a, 0x31324e, 0x8584a7, 0xfff3d7 },
    [SPRING]   = { "spring", 0x2c1f37, 0x856589, 0xf6bbc0, 0xffebce },
    [SUMMER]   = { "summer", 0x102728, 0x367589, 0xc7d89d, 0xfff3bc },
    [AUTUMN]   = { "autumn", 0x301d24, 0x9a4b39, 0xefad6e, 0xffe1a8 },
    [WINTER]   = { "winter", 0x0f1b30, 0x213961, 0x85b4d0, 0xfff5d5 },
    [SUMI]        = { "sumi-fuji",    0x101010, 0x191919, 0x494646, 0xc09a9c },
    [UNDERTOW]    = { "undertow",     0x0f0f12, 0x19191d, 0x62616f, 0xc5c3d1 },
    [LAST_TRAIN]  = { "last-train",   0x101010, 0x222223, 0x827563, 0xf5d9a8 },
    [GARDEN]      = { "still-garden", 0x101311, 0x202421, 0x748375, 0xd8e2d8 },
    [CONTOUR]     = { "contour",      0x0f1010, 0x171919, 0x374040, 0xa8caca },
    [AFTER_HOURS] = { "after-hours",  0x100f11, 0x201d21, 0x655966, 0xe8d5e8 },
    [SNOW_LINE]   = { "snow-line",    0x0f1012, 0x1a1b1d, 0x555c66, 0xe2e5e9 },
    [GINKGO]      = { "ginkgo",       0x10100e, 0x1d1d1a, 0x646251, 0xe5e1ba },
};

static enum landscape view;
static unsigned accent;
static gboolean inlay;
static enum control mode;
static int level;
static GtkWidget *window;
static guint expiry;
static double position, start_position;
static gint64 start_time;
static guint tick;

static gboolean snowing(void) {
    return view == SNOW || view == WINTER || view == SNOW_LINE;
}

static gboolean open_water(void) {
    return view == OFFSHORE || view == UNDERTOW;
}

static unsigned mix(unsigned a, unsigned b, double t) {
    unsigned result = 0;
    for (int shift = 0; shift <= 16; shift += 8) {
        int x = (a >> shift) & 255, y = (b >> shift) & 255;
        result |= (unsigned)(x + (y - x) * t + .5) << shift;
    }
    return result;
}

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

static void band(cairo_t *c, unsigned rgb, double x, double y, double width) {
    shape(c, rgb, x,y, x+width,y, x+width-2,y+1, x-2,y+1);
}

static void glow(cairo_t *c, unsigned rgb, double x, double y, double radius, double opacity) {
    cairo_pattern_t *falloff = cairo_pattern_create_radial(x,y,0, x,y,radius);
    cairo_pattern_add_color_stop_rgba(falloff, 0, 1,1,1, opacity);
    cairo_pattern_add_color_stop_rgba(falloff, 1, 1,1,1, 0);
    color(c, rgb);
    cairo_mask(c, falloff);
    cairo_pattern_destroy(falloff);
}

static void stop(cairo_pattern_t *gradient, double at, unsigned rgb) {
    cairo_pattern_add_color_stop_rgb(gradient, at, (rgb >> 16) / 255.,
                                     ((rgb >> 8) & 255) / 255., (rgb & 255) / 255.);
}

/* Mirror the scenery for audio so the wave doesn't hide it. */
static void opposite_bank(cairo_t *c) {
    if (mode != BRIGHTNESS) {
        cairo_translate(c, 262, 0);
        cairo_scale(c, -1, 1);
    }
}

static void sky(cairo_t *c, double light) {
    const struct scene *s = &scenes[view];
    unsigned horizon = mix(s->ink, s->horizon, .25 + .75 * light);
    cairo_pattern_t *gradient = cairo_pattern_create_linear(0, -5, 0, 46);
    stop(gradient, 0, mix(s->ink, s->sky, light));
    stop(gradient, .8, horizon);
    stop(gradient, 1, mix(horizon, s->light, .20 * light));
    cairo_set_source(c, gradient);
    cairo_paint(c);
    cairo_pattern_destroy(gradient);

    /* Keep the light on the opposite side of the peak from the breaker. */
    double x = mode == BRIGHTNESS ? 81 : 182;
    double y = 45 - 30 * light;
    if (!open_water()) {
        glow(c, s->light, x, y, 47, .38 * light);
        if (snowing() || view == AFTER_HOURS) {
            /* A cutout crescent so the gradient shows through the dark side. */
            cairo_arc(c, x, y, 10, G_PI/6, 1.5*G_PI);
            cairo_curve_to(c, x-7,y-3, x-2,y+6, x+8.66,y+5);
            color(c, s->light);
            cairo_fill(c);
        } else {
            disk(c, view == SUMI ? accent : mix(s->horizon, s->light, .55 + .45 * light), x, y, 13);
        }
    }

    /* Flat ribbons of mist, with a heavier cloud bank over open water. */
    unsigned cloud = mix(s->sky, horizon, .63);
    band(c, cloud, 7,17,35);
    band(c, cloud, 25,20,33);
    band(c, cloud, 207,23,34);
    band(c, cloud, 226,20,42);
    if (open_water() || view == SUMMER) {
        cairo_save(c);
        opposite_bank(c);
        cairo_translate(c, 0, 4 - 6*light);
        color(c, open_water() ? mix(s->ink, horizon, .27) : mix(horizon, s->light, .48));
        cairo_move_to(c, 0,4);
        cairo_curve_to(c, 12,-1, 23,4, 24,11);
        cairo_curve_to(c, 33,7, 44,10, 46,17);
        cairo_line_to(c, 64,19);
        cairo_line_to(c, 0,19);
        cairo_fill(c);
        cairo_restore(c);
    }
    if (view == OFFSHORE) {
        glow(c, s->light, 104, 38, 76, .45 * light);
        cairo_set_source_rgba(c, .78, .84, .95, .36);
        for (int i = 0; i < 55; i++) {
            cairo_move_to(c, (i*83)%263 - 3*position, (i*i*13)%47 - 9 + 7*position);
            cairo_rel_line_to(c, -2, 5);
        }
        cairo_set_line_width(c, .6);
        cairo_stroke(c);
    }
}

static void mountain(cairo_t *c) {
    const struct scene *s = &scenes[view];
    unsigned slope = mix(s->ink, s->sky, .59);
    unsigned ridge = mix(s->ink, accent, .30);
    unsigned snow = mix(s->light, 0xffffff, .61);
    shape(c, mix(s->sky, s->horizon, .47), 0,27, 38,38, 48,34, 62,38, 70,36, 100,45,
          156,46, 187,34, 198,39, 230,29, 243,33, 262,27, 262,65, 0,65);
    /* Snowfields follow the folds down both faces of Fuji. */
    shape(c, slope, 45,53, 86,43, 109,32, 131,14, 142,14, 161,29, 181,39, 221,52, 131,60);
    shape(c, accent, 57,51, 86,43, 109,32, 131,14, 139,14, 137,33, 119,44, 125,36, 99,48);
    shape(c, ridge, 130,42, 142,23, 143,35, 151,32, 172,45, 147,37);
    shape(c, snow, 103,35, 118,25, 131,14, 142,14, 158,27, 167,32, 151,26,
          155,31, 141,20, 139,27, 136,21, 122,33, 126,26, 116,33, 119,29);
    shape(c, mix(accent, snow, .53), 141,20, 151,26, 155,31);
    if (view == CONTOUR) {
        /* Trace successive elevation lines across the cone. */
        cairo_set_line_width(c, .8);
        for (int i = 0; i < 6; i++) {
            double y = 24 + 4*i, w = 11 + 4*i;
            cairo_move_to(c, 136-w, y);
            cairo_curve_to(c, 134-w/2,y-6, 139+w/2,y+3, 136+w,y-1);
            color(c, i%3 ? s->ink : s->light);
            cairo_stroke(c);
        }
    }
    shape(c, ridge, 0,29, 27,38, 41,36, 55,41, 78,42, 105,48, 130,50, 166,44,
          184,42, 198,46, 221,38, 237,39, 262,30, 262,65, 0,65);
    shape(c, s->ink, 0,40, 26,44, 52,49, 74,48, 102,52, 145,54, 182,48, 199,49,
          233,43, 262,38, 262,65, 0,65);
}

/* Landmarks sit on the far bank, behind the moving water. */
static void shore(cairo_t *c) {
    unsigned ink = scenes[view].ink;
    if (view == CEDAR || view == SUMMER || view == GARDEN || snowing()) {
        for (int i = 0; i < 22; i++) {
            double x = i < 11 ? 5*i : 262 - 5*(i-11);
            double edge = MIN(x, 262-x);
            double h = (22 + i*17%12) * (1 - edge/64);
            if ((snowing() || view == GARDEN) && x > 222 && x < 255) h *= .31;
            double y = 43 + edge*.15;
            double w = h*.22;
            shape(c, i%3 ? ink : mix(ink, accent, .17), x-w,y, x-.40*w,y-.42*h,
                  x-.77*w,y-.42*h, x,y-h, x+.77*w,y-.42*h, x+.40*w,y-.42*h, x+w,y);
        }
    }
    if (view == DAWN || view == WINTER || view == GARDEN) {
        shape(c, ink, 219,18, 233,20, 245,20, 259,18, 256,22, 245,23, 233,23, 222,22);
        shape(c, ink, 224,26, 254,26, 254,28, 224,28);
        shape(c, ink, 229,21, 232,21, 231,46, 227,46);
        shape(c, ink, 246,21, 249,21, 251,44, 247,44);
        for (int x = 234; x <= 244; x += 10) {
            glow(c, 0xffab53, x, 30, 6, .58);
            disk(c, 0xffd08c, x, 30, 1.3);
        }
    } else if (view == CROSSING || view == LAST_TRAIN) {
        cairo_save(c);
        opposite_bank(c);
        double track = mode == BRIGHTNESS ? 41 : 32;
        shape(c, ink, 0,track, 96,track, 105,track+2, 0,track+2);
        for (int x = 10; x < 96; x += 19)
            shape(c, ink, x,track, x+3,track, x+3,50, x,50);
        cairo_translate(c, 10*position - 10, track-41);
        for (int x = 2; x < 62; x += 21) {
            shape(c, ink, x,40, x,33, x+17,33, x+20,37, x+20,40);
            for (int i = 2; i < 17; i += 4)
                shape(c, 0xffd897, x+i,35, x+i+2,35, x+i+2,37, x+i,37);
        }
        cairo_restore(c);
    } else if (view == SNOW || view == SNOW_LINE) {
        shape(c, ink, 231,26, 249,26, 249,45, 231,45);
        shape(c, 0xe3e3ed, 224,26, 235,19, 243,19, 256,26);
        shape(c, ink, 224,26, 256,26, 251,29, 229,29);
        glow(c, 0xffad56, 240, 33, 12, .9);
        shape(c, 0xffdb99, 235,30, 245,30, 245,35, 235,35);
        shape(c, ink, 239,30, 240,30, 240,35, 239,35);
        band(c, 0xc3c9db, 229,36,24);
    } else if (view == AFTER_HOURS) {
        /* A row of shopfronts, lit windows and hanging signs. */
        for (int i = 0; i < 4; i++) {
            int x = 214 + 13*i, y = 24 - 4*i + 7*(i%2);
            shape(c, ink, x,y, x+13,y, x+13,45, x,45);
            for (int j = 0; j < 3; j++)
                shape(c, j == i ? accent : 0x514651, x+2+3*j,y+3, x+4+3*j,y+3,
                      x+4+3*j,y+7, x+2+3*j,y+7);
            glow(c, accent, x, y+10, 8, .7);
            shape(c, scenes[view].light, x-2,y+6, x+1,y+6, x+1,y+14, x-2,y+14);
        }
    }
}

static void drift(cairo_t *c) {
    if (view == SPRING || view == AUTUMN || view == GINKGO) {
        unsigned leaf = view == GINKGO ? accent : view == SPRING ? 0xffb7cc : 0xee8039;
        cairo_save(c);
        opposite_bank(c);
        shape(c, scenes[view].ink, 0,3, 17,8, 38,3, 63,1, 41,6, 30,11,
              47,16, 25,13, 13,15, 0,12);
        for (int i = 0; i < 46; i++) {
            int x = i*17%61, y = (i*i*13%19) - x/5;
            unsigned hue = mix(leaf, scenes[view].ink, .14 * (i%5));
            disk(c, hue, x, y, 2 + i%3);
            disk(c, hue, x+3, y+2, 1.7);
        }
        cairo_restore(c);
        for (int i = 0; i < 16; i++) {
            double x = (i*73)%248 + 8*position, y = (i*23)%51 + 5*position;
            if (view == SPRING)
                shape(c, leaf, x,y, x+4,y-2, x+2,y+1, x-1,y+1);
            else if (view == GINKGO)
                shape(c, leaf, x,y+2, x-3,y-1, x-1,y-3, x,y-1, x+1,y-3, x+3,y-2);
            else
                shape(c, leaf, x,y, x-2,y-2, x,y-1, x+1,y-4, x+2,y-1, x+4,y-1, x+1,y+1);
        }
    } else if (snowing()) {
        for (int i = 0; i < 65; i++) {
            double y = (i*i*7)%67 - 6 + (3 + i%4)*position;
            disk(c, 0xf5f5fa, (i*73)%262 - 2*position, y, .38 + .24*(i%3));
        }
    }
}

static void boat(cairo_t *c, gboolean muted) {
    cairo_save(c);
    cairo_translate(c, 202, 3.5);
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
    unsigned deep = scenes[view].ink;
    unsigned foam = mix(accent, 0xffffff, .79);
    /* Stretch the curl, but keep the spray round at every volume. */
    cairo_save(c);
    cairo_translate(c, 0, 4 + 3*p);
    cairo_scale(c, 1, MIN(3*p, .16 + .84*p));
    crest(c);
    cairo_curve_to(c, 57,-33, 46,-16, 68,-5);
    cairo_curve_to(c, 85,3, 104,4, 135,-1);
    cairo_curve_to(c, 99,11, 79,4, 52,6);
    cairo_curve_to(c, 26,8, 18,19, -2,24);
    color(c, mix(deep, accent, .56));
    cairo_fill(c);

    cairo_move_to(c, -2,11);
    cairo_curve_to(c, 24,3, 34,-29, 46,-24);
    cairo_curve_to(c, 37,-26, 30,8, -2,16);
    color(c, mix(deep, accent, .22));
    cairo_fill(c);
    cairo_move_to(c, -2,3);
    cairo_curve_to(c, 18,-1, 31,-26, 43,-27);
    cairo_curve_to(c, 26,-17, 24,2, -2,8);
    color(c, mix(accent, foam, .27));
    cairo_fill(c);
    cairo_move_to(c, 44,-19);
    cairo_curve_to(c, 50,-7, 65,3, 86,4);
    cairo_curve_to(c, 64,4, 44,-4, 44,-19);
    color(c, accent);
    cairo_fill(c);

    crest(c);
    cairo_curve_to(c, 71,-26, 68,-25, 70,-18);
    cairo_curve_to(c, 63,-30, 56,-23, 61,-16);
    cairo_curve_to(c, 55,-21, 55,-7, 82,0);
    cairo_curve_to(c, 45,-3, 53,-30, 43,-29);
    cairo_line_to(c, 35,-23);
    cairo_line_to(c, 38,-29);
    cairo_curve_to(c, 20,-11, 14,-8, -2,-6);
    color(c, mix(accent, foam, MIN(1, .4 + p*1.45)));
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
    const struct scene *s = &scenes[view];
    cairo_translate(c, 0, 52 - 11*p);
    for (int i = 0; i < 5; ++i) {
        double y = 6*i, shift = 6*i;
        double amp = .15 + (.65 + .18*i)*p;
        cairo_move_to(c, -2,y);
        cairo_curve_to(c, 36,y, 58,y-8*amp, 91,y);
        cairo_curve_to(c, 128-shift,y+10*amp, 140-shift,y-6*amp, 173-shift,y-2*amp);
        cairo_curve_to(c, 202-shift,y+amp, 212-shift,y+6*amp, 237-shift,y-amp);
        cairo_curve_to(c, 245-shift,y-3*amp, 253-shift,y-4*amp, 264,y-3*amp);
        cairo_line_to(c, 264,35);
        cairo_line_to(c, -2,35);
        color(c, mix(s->ink, accent, .42 - .10*i));
        cairo_fill_preserve(c);
        color(c, i == 0 ? accent : mix(s->ink, accent, .54));
        cairo_set_line_width(c, .75);
        cairo_stroke(c);
    }
    if (!open_water() && !muted) {
        unsigned shine = mix(accent, s->light, .62);
        band(c, shine, 172,1,21);
        band(c, shine, 179,4,10);
        band(c, accent, 169,8,20);
        band(c, accent, 177,12,9);
    }
    boat(c, muted);
    if (p > 0)
        breaker(c, p);
}

static void lake(cairo_t *c) {
    const struct scene *s = &scenes[view];
    shape(c, mix(s->ink, s->horizon, .36), 0,53, 262,53, 262,65, 0,65);
    shape(c, mix(s->ink, accent, .26), 90,53, 183,53, 146,62, 129,62);
    shape(c, s->ink, 0,50, 71,55, 25,59, 0,59);
    shape(c, s->ink, 262,48, 182,54, 226,58, 262,59);
    unsigned shine = mix(accent, s->light, position);
    band(c, shine, 72,54,22);
    band(c, shine, 79,57,11);
    band(c, shine, 66,60,25);
    band(c, accent, 78,63,10);
    band(c, accent, 149,56,21);
    band(c, accent, 187,61,31);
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

static void meter(cairo_t *c) {
    double p = fraction();
    gboolean muted = level < 0;
    shape(c, 0x363636, 42,93, 225,93, 224,97, 41,97);
    if (p > 0)
        shape(c, accent, 42,93, 42+183*p,93, 41+183*p,97, 41,97);
    /* The slanted icon tab shares Waybar's face and 3px leading edge. */
    unsigned ink = muted ? 0xd09a9f : accent;
    shape(c, ink, 11,83, 38,83, 31,107, 4,107);
    if (inlay)
        shape(c, 0x262626, 14,83, 38,83, 31,107, 7,107);
    color(c, inlay ? ink : 0x0f0f0f);
    const char *icon = "󰖨";
    if (mode == VOLUME)
        icon = muted ? "󰝟" : level < 34 ? "󰕿" : level < 67 ? "󰖀" : "󰕾";
    else if (mode == MIC)
        icon = muted ? "󰍭" : "󰍬";
    label(c, inlay ? 23 : 21, mode == BRIGHTNESS ? "FiraCode Nerd Font Propo 17px" : "Fuji Status 16px", icon, FALSE);
    color(c, muted ? ink : 0xf0f0f0);
    char text[16];
    g_snprintf(text, sizeof text, "%d%%", level);
    label(c, 275, "FiraCode Nerd Font Medium 13px", muted ? "Muted" : text, TRUE);
}

static gboolean draw(GtkWidget *area G_GNUC_UNUSED, cairo_t *c, gpointer data G_GNUC_UNUSED) {
    gboolean muted = level < 0;
    double light = mode == BRIGHTNESS ? position : muted ? .25 : 1;
    color(c, inlay ? 0x393939 : mix(0x0f0f0f, accent, .61));
    cairo_paint(c);
    color(c, 0x0f0f0f);
    cairo_rectangle(c, 1, 1, 286, 116);
    cairo_fill(c);

    /* Extend the print to the frame, keeping the sun and moon round. */
    cairo_save(c);
    cairo_rectangle(c, 1, 1, 286, 76);
    cairo_clip(c);
    cairo_translate(c, 1, 77 - 65 * 286./262);
    cairo_scale(c, 286./262, 286./262);
    sky(c, light);
    mountain(c);
    shore(c);
    if (mode == BRIGHTNESS) {
        lake(c);
    } else {
        cairo_save(c);
        sea(c, position, muted);
        cairo_restore(c);
    }
    drift(c);
    cairo_set_source_rgba(c, .03, .04, .08, (1 - light) * .42);
    cairo_paint(c);
    cairo_restore(c);
    meter(c);
    return TRUE;
}

/* Ease the sunrise and the tide. The readout always shows the actual level. */
static gboolean animate(GtkWidget *area, GdkFrameClock *clock, gpointer data G_GNUC_UNUSED) {
    double elapsed = (gdk_frame_clock_get_frame_time(clock) - start_time) / 180000.;
    double remaining = CLAMP(1 - elapsed, 0, 1);
    position = fraction() + (start_position - fraction()) * remaining * remaining * remaining;
    gtk_widget_queue_draw(area);
    if (remaining > 0)
        return G_SOURCE_CONTINUE;
    tick = 0;
    return G_SOURCE_REMOVE;
}

static gboolean dismiss(gpointer app) {
    g_application_quit(app);
    return G_SOURCE_REMOVE;
}

static int show(GApplication *app, GApplicationCommandLine *command, gpointer data G_GNUC_UNUSED) {
    g_auto(GStrv) args = g_application_command_line_get_arguments(command, NULL);
    if (g_strv_length(args) != 7)
        return 1;
    /* A repeat can arrive from a different workspace in the same process. */
    view = DAWN;
    for (unsigned i = 0; i < G_N_ELEMENTS(scenes); i++)
        if (g_str_equal(args[3], scenes[i].id)) view = i;
    accent = g_ascii_strtoull(args[4], NULL, 16);
    inlay = g_str_equal(args[6], "inlay");
    enum control previous = mode;
    mode = g_str_equal(args[1], "brightness") ? BRIGHTNESS : g_str_equal(args[1], "mic") ? MIC : VOLUME;
    level = atoi(args[2]);
    /* Start a fresh animation in the direction of the key. Repeats continue
     * from the position already on screen, even if the direction reverses. */
    if (!window || previous != mode) {
        double offset = g_str_equal(args[5], "down") ? .18 : -.18;
        position = CLAMP(fraction() + offset, 0., 1.);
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
    start_position = position;
    start_time = g_get_monotonic_time();
    if (!tick && position != fraction())
        tick = gtk_widget_add_tick_callback(window, animate, NULL, NULL);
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
