#include "ui.h"
#include "panels.h"
#include <gtk-layer-shell.h>

/* All selection coordinates are logical desktop pixels, including on mixed-DPI outputs. */
typedef struct {
    GtkWidget *window;
    GdkRectangle bounds;
} Output;

enum { LEFT = 1, TOP = 2, RIGHT = 4, BOTTOM = 8, MOVE = 16 };
static Output *outputs, *active;
static int count, drag, start_x, start_y;
static GdkRectangle desktop, area, initial, tools;
static GdkRGBA accent;
static FujiFont interface_font;
static GApplicationCommandLine *request;
static void finish(gboolean captured);

static void redraw(void) {
    GdkRectangle b = active->bounds;
    tools.width = MIN(456, b.width);
    tools.height = 54;
    tools.x = CLAMP(area.x + (area.width - tools.width) / 2, b.x, b.x + b.width - tools.width);
    tools.y = area.y + area.height + 12;
    if (tools.y + tools.height > b.y + b.height)
        tools.y = area.y - tools.height - 12;
    tools.y = CLAMP(tools.y, b.y, b.y + b.height - tools.height);
    for (int i = 0; i < count; i++) gtk_widget_queue_draw(outputs[i].window);
}

static void restyle(const FujiTheme *theme) {
    interface_font = theme->font;
    g_autofree char *hex = g_strconcat("#", theme->accent, NULL);
    gdk_rgba_parse(&accent, hex);
    redraw();
}

static void label(cairo_t *cr, int x, int y, const char *text, gboolean bold) {
    g_autoptr(PangoLayout) layout = pango_cairo_create_layout(cr);
    g_autoptr(PangoFontDescription) font = fuji_face(interface_font, bold ? 13 : 12,
                                                  bold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_NORMAL);
    pango_layout_set_font_description(layout, font);
    pango_layout_set_text(layout, text, -1);
    int w, h;
    pango_layout_get_pixel_size(layout, &w, &h);
    cairo_move_to(cr, x - w / 2, y - h / 2);
    pango_cairo_show_layout(cr, layout);
}

static gboolean draw(GtkWidget *widget G_GNUC_UNUSED, cairo_t *cr, Output *out) {
    int x = area.x, y = area.y, w = area.width, h = area.height;
    GdkRectangle b = out->bounds;
    cairo_translate(cr, -b.x, -b.y);
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgba(cr, 0, 0, 0, .55);
    cairo_paint(cr);
    if (!w || !h) {
        cairo_set_source_rgb(cr, .95, .95, .95);
        label(cr, b.x + b.width / 2, b.y + b.height - 44,
              "Drag to select     Shift + release  Capture     Esc  Cancel", FALSE);
        return TRUE;
    }
    cairo_set_source_rgba(cr, 0, 0, 0, 0);
    cairo_rectangle(cr, x, y, w, h);
    cairo_fill(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_set_source_rgba(cr, 1, 1, 1, .18);
    for (int i = 1; i <= 2; i++) {
        cairo_rectangle(cr, x + w * i / 3, y, 1, h);
        cairo_rectangle(cr, x, y + h * i / 3, w, 1);
    }
    cairo_fill(cr);
    gdk_cairo_set_source_rgba(cr, &accent);
    cairo_rectangle(cr, x, y, w, h);
    cairo_set_line_width(cr, 2);
    cairo_stroke(cr);
    for (int i = 0; i <= 2; i++)
        for (int j = 0; j <= 2; j++)
            if (i != 1 || j != 1) cairo_rectangle(cr, x + i * w / 2 - 4, y + j * h / 2 - 4, 8, 8);
    cairo_fill(cr);
    if (out != active) return TRUE;
    int end = tools.x + tools.width, cy = tools.y + 27;
    cairo_set_source_rgb(cr, .06, .06, .06);
    gdk_cairo_rectangle(cr, &tools);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, .15, .15, .15);
    cairo_stroke(cr);
    cairo_rectangle(cr, end - 194, cy - 15, 74, 30);
    cairo_rectangle(cr, end - 110, cy - 15, 98, 30);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, .85, .85, .85);
    label(cr, end - 157, cy, "Cancel", FALSE);
    if (tools.width >= 440) label(cr, end - 276, cy, "↑ ↓ ← →  Nudge", FALSE);
    gdk_cairo_set_source_rgba(cr, &accent);
    g_autofree char *size = g_strdup_printf("%d × %d", w, h);
    label(cr, tools.x + 64, cy, size, TRUE);
    cairo_rectangle(cr, end - 110, cy - 15, 98, 30);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, .06, .06, .06);
    label(cr, end - 61, cy, "Capture ↵", TRUE);
    return TRUE;
}

static void capture(void) {
    if (!area.width || !area.height) return;
    for (int i = 0; i < count; i++)
        if (gdk_rectangle_intersect(&outputs[i].bounds, &area, NULL)) {
            finish(TRUE);
            return;
        }
}

static void move(int dx, int dy) {
    area.x = CLAMP(initial.x + dx, desktop.x, desktop.x + desktop.width - area.width);
    area.y = CLAMP(initial.y + dy, desktop.y, desktop.y + desktop.height - area.height);
}

static gboolean key(GtkWidget *widget G_GNUC_UNUSED, GdkEventKey *e) {
    int step = (e->state & GDK_CONTROL_MASK) ? 10 : 1;
    int dx = 0, dy = 0;
    switch (e->keyval) {
    case GDK_KEY_Escape: region_cancel(); return TRUE;
    case GDK_KEY_Return: case GDK_KEY_KP_Enter: capture(); return TRUE;
    case GDK_KEY_Left: dx = -step; break;
    case GDK_KEY_Right: dx = step; break;
    case GDK_KEY_Up: dy = -step; break;
    case GDK_KEY_Down: dy = step; break;
    default: return FALSE;
    }
    if (drag || !area.width || !area.height) return TRUE;
    initial = area;
    if (e->state & GDK_SHIFT_MASK) {
        area.width = CLAMP(area.width + dx, 1, desktop.x + desktop.width - area.x);
        area.height = CLAMP(area.height + dy, 1, desktop.y + desktop.height - area.y);
    } else move(dx, dy);
    redraw();
    return TRUE;
}

static gboolean press(GtkWidget *widget G_GNUC_UNUSED, GdkEventButton *e, Output *out) {
    if (e->button == 3) region_cancel();
    if (e->button != 1 || e->type != GDK_BUTTON_PRESS) return TRUE;
    int x = out->bounds.x + e->x, y = out->bounds.y + e->y;
    int end = tools.x + tools.width;
    if (out == active && area.width && area.height && ABS(y - tools.y - 27) <= 15) {
        if (x >= end - 110 && x < end - 12) { capture(); return TRUE; }
        if (x >= end - 194 && x < end - 120) { region_cancel(); return TRUE; }
    }
    active = out;
    start_x = x;
    start_y = y;
    initial = area;
    int right = area.x + area.width, bottom = area.y + area.height;
    if (area.width && area.height && x >= area.x - 6 && x <= right + 6 &&
        y >= area.y - 6 && y <= bottom + 6) {
        drag = ABS(x - area.x) <= 6 ? LEFT : ABS(x - right) <= 6 ? RIGHT : 0;
        drag |= ABS(y - area.y) <= 6 ? TOP : ABS(y - bottom) <= 6 ? BOTTOM : 0;
        if (!drag) drag = MOVE;
    } else {
        initial = area = (GdkRectangle){x, y, 0, 0};
        drag = RIGHT | BOTTOM;
    }
    redraw();
    return TRUE;
}

static void update(Output *out, int x, int y) {
    x = CLAMP(x + out->bounds.x, desktop.x, desktop.x + desktop.width);
    y = CLAMP(y + out->bounds.y, desktop.y, desktop.y + desktop.height);
    if (drag == MOVE) move(x - start_x, y - start_y);
    else {
        int l = drag & LEFT ? x : initial.x, r = drag & RIGHT ? x : initial.x + initial.width;
        int t = drag & TOP ? y : initial.y, b = drag & BOTTOM ? y : initial.y + initial.height;
        area = (GdkRectangle){MIN(l, r), MIN(t, b), ABS(r - l), ABS(b - t)};
    }
    redraw();
}

static gboolean motion(GtkWidget *w G_GNUC_UNUSED, GdkEventMotion *e, Output *out) {
    if (drag) update(out, e->x, e->y);
    return TRUE;
}

static gboolean release(GtkWidget *w G_GNUC_UNUSED, GdkEventButton *e, Output *out) {
    if (drag && e->button == 1) {
        update(out, e->x, e->y);
        drag = 0;
        if (e->state & GDK_SHIFT_MASK) capture();
    }
    return TRUE;
}

void region_cancel(void) {
    if (request) finish(FALSE);
}

/* Hold the caller's stdout until the selection completes, without nesting the
 * GTK main loop or blocking the other panels. */
int region_select(GApplicationCommandLine *cmd) {
    if (request) return 1;
    GdkDisplay *display = gdk_display_get_default();
    count = gdk_display_get_n_monitors(display);
    if (!count || !gtk_layer_is_supported()) return 1;
    request = g_object_ref(cmd);
    drag = 0;
    area = (GdkRectangle){0};
    active = outputs = g_new0(Output, count);
    g_autoptr(GdkCursor) cursor = gdk_cursor_new_from_name(display, "crosshair");
    for (int i = 0; i < count; i++) {
        Output *out = &outputs[i];
        GdkMonitor *monitor = gdk_display_get_monitor(display, i);
        gdk_monitor_get_geometry(monitor, &out->bounds);
        if (i) gdk_rectangle_union(&desktop, &out->bounds, &desktop);
        else desktop = out->bounds;
        GtkWidget *w = out->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_widget_set_visual(w, gdk_screen_get_rgba_visual(gtk_widget_get_screen(w)));
        gtk_widget_set_app_paintable(w, TRUE);
        gtk_layer_init_for_window(GTK_WINDOW(w));
        gtk_layer_set_namespace(GTK_WINDOW(w), "fuji-region");
        gtk_layer_set_monitor(GTK_WINDOW(w), monitor);
        gtk_layer_set_layer(GTK_WINDOW(w), GTK_LAYER_SHELL_LAYER_OVERLAY);
        gtk_layer_set_keyboard_mode(GTK_WINDOW(w), GTK_LAYER_SHELL_KEYBOARD_MODE_EXCLUSIVE);
        gtk_layer_set_exclusive_zone(GTK_WINDOW(w), -1);
        for (int edge = 0; edge < GTK_LAYER_SHELL_EDGE_ENTRY_NUMBER; edge++)
            gtk_layer_set_anchor(GTK_WINDOW(w), edge, TRUE);
        gtk_widget_add_events(w, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_BUTTON1_MOTION_MASK);
        g_signal_connect(w, "draw", G_CALLBACK(draw), out);
        g_signal_connect(w, "key-press-event", G_CALLBACK(key), NULL);
        g_signal_connect(w, "button-press-event", G_CALLBACK(press), out);
        g_signal_connect(w, "button-release-event", G_CALLBACK(release), out);
        g_signal_connect(w, "motion-notify-event", G_CALLBACK(motion), out);
        gtk_widget_show(w);
        gdk_window_set_cursor(gtk_widget_get_window(w), cursor);
    }
    fuji_watch_theme(G_OBJECT(outputs[0].window), restyle);
    g_signal_connect(display, "monitor-removed", G_CALLBACK(region_cancel), NULL);
    g_signal_connect(display, "monitor-added", G_CALLBACK(region_cancel), NULL);
    return 0;
}

static void finish(gboolean captured) {
    GdkDisplay *display = gdk_display_get_default();
    g_signal_handlers_disconnect_by_func(display, region_cancel, NULL);
    for (int i = 0; i < count; i++) gtk_widget_destroy(outputs[i].window);
    gdk_display_sync(display);
    g_clear_pointer(&outputs, g_free);
    if (captured) g_application_command_line_print(request, "%d,%d %dx%d\n", area.x, area.y, area.width, area.height);
    g_application_command_line_set_exit_status(request, captured ? 0 : 1);
    g_clear_object(&request);
}
