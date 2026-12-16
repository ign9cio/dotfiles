#include "installer.h"

const char *titles[] = {"Language & region", "Network", "Storage", "Account", "Review"};

void style(GtkWidget *widget, const char *name) {
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), name);
}

static GtkWidget *box(GtkWidget *parent, GtkOrientation orientation, int spacing) {
    GtkWidget *child = gtk_box_new(orientation, spacing);
    gtk_container_add(GTK_CONTAINER(parent), child);
    return child;
}

GtkWidget *label(GtkWidget *parent, const char *text, const char *css) {
    GtkWidget *child = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(child), 0);
    if (css) style(child, css);
    gtk_container_add(GTK_CONTAINER(parent), child);
    return child;
}

static GtkWidget *paragraph(GtkWidget *parent, const char *text) {
    GtkWidget *child = label(parent, text, "muted");
    gtk_label_set_line_wrap(GTK_LABEL(child), TRUE);
    gtk_label_set_line_wrap_mode(GTK_LABEL(child), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(child), 1);
    return child;
}

static GtkWidget *button(GtkWidget *parent, const char *text, const char *css) {
    GtkWidget *child = gtk_button_new_with_label(text);
    style(child, css);
    gtk_container_add(GTK_CONTAINER(parent), child);
    return child;
}

static void render_art(cairo_t *cr, Installer *app, double w, double h) {
    double iw = gdk_pixbuf_get_width(app->wallpaper), ih = gdk_pixbuf_get_height(app->wallpaper);
    /* Anchor the summit above the steps. Fade into the panel on tall displays
     * rather than zooming in until the sun is cropped away. */
    double scale = (w / 555.) * (1080. / iw);
    cairo_set_source_rgb(cr, .06, .06, .06);
    cairo_paint(cr);
    cairo_save(cr);
    cairo_translate(cr, w * .5 - iw * scale * .524, h * .315 - ih * scale * .41);
    cairo_scale(cr, scale, scale);
    gdk_cairo_set_source_pixbuf(cr, app->wallpaper, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BEST);
    cairo_pattern_t *fade = cairo_pattern_create_linear(0, 0, 0, ih);
    cairo_pattern_add_color_stop_rgba(fade, 0, 1, 1, 1, 0);
    cairo_pattern_add_color_stop_rgba(fade, .19, 1, 1, 1, 1);
    cairo_pattern_add_color_stop_rgba(fade, .8, 1, 1, 1, 1);
    cairo_pattern_add_color_stop_rgba(fade, 1, 1, 1, 1, 0);
    cairo_mask(cr, fade);
    cairo_pattern_destroy(fade);
    cairo_restore(cr);
    cairo_pattern_t *shade = cairo_pattern_create_linear(0, 0, 0, h);
    double start = CLAMP(1 - 285 / h, .32, .72);
    cairo_pattern_add_color_stop_rgba(shade, 0, .055, .047, .07, .78);
    cairo_pattern_add_color_stop_rgba(shade, .22, .055, .047, .07, 0);
    cairo_pattern_add_color_stop_rgba(shade, MAX(.22, start - .25), .055, .047, .07, 0);
    cairo_pattern_add_color_stop_rgba(shade, start, .055, .047, .07, .74);
    cairo_pattern_add_color_stop_rgba(shade, 1, .055, .047, .07, .985);
    cairo_set_source(cr, shade);
    cairo_paint(cr);
    cairo_pattern_destroy(shade);
}

static gboolean draw_art(GtkWidget *widget, cairo_t *cr, Installer *app) {
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);
    int scale = gtk_widget_get_scale_factor(widget);
    double old_scale = 0, unused;
    if (app->art_cache) cairo_surface_get_device_scale(app->art_cache, &old_scale, &unused);
    if (old_scale != scale || cairo_image_surface_get_width(app->art_cache) != width * scale ||
        cairo_image_surface_get_height(app->art_cache) != height * scale) {
        if (app->art_cache) cairo_surface_destroy(app->art_cache);
        app->art_cache = cairo_image_surface_create(CAIRO_FORMAT_RGB24, width * scale, height * scale);
        cairo_surface_set_device_scale(app->art_cache, scale, scale);
        cairo_t *cache = cairo_create(app->art_cache);
        render_art(cache, app, width, height);
        cairo_destroy(cache);
    }
    cairo_set_source_surface(cr, app->art_cache, 0, 0);
    cairo_paint(cr);
    return FALSE;
}

static void sidebar(Installer *app) {
    app->wallpaper = gdk_pixbuf_new_from_resource(RESOURCE "wallpaper.jpg", NULL);
    g_signal_connect(app->art, "draw", G_CALLBACK(draw_art), app);
    GtkWidget *brand = box(app->art, GTK_ORIENTATION_HORIZONTAL, 16);
    style(brand, "brand");
    g_autoptr(GdkPixbuf) icon = gdk_pixbuf_new_from_resource_at_scale(
        RESOURCE "mountain.svg", 160, 64, TRUE, NULL);
    cairo_surface_t *logo = gdk_cairo_surface_create_from_pixbuf(icon, 2, NULL);
    gtk_container_add(GTK_CONTAINER(brand), gtk_image_new_from_surface(logo));
    cairo_surface_destroy(logo);
    label(brand, "Fuji", "wordmark");
    label(brand, "Installer", "product");

    GtkWidget *progress = box(app->art, GTK_ORIENTATION_VERTICAL, 0);
    style(progress, "steps");
    gtk_widget_set_vexpand(progress, TRUE);
    gtk_widget_set_valign(progress, GTK_ALIGN_END);
    for (int i = 0; i < STEPS; i++) {
        GtkWidget *row = app->steps[i] = box(progress, GTK_ORIENTATION_HORIZONTAL, 21);
        app->numbers[i] = label(row, "", "number");
        gtk_label_set_xalign(GTK_LABEL(app->numbers[i]), .5);
        label(row, titles[i], "step");
        if (i + 1 == STEPS) break;
        GtkWidget *connector = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
        gtk_widget_set_halign(connector, GTK_ALIGN_START);
        style(connector, "connector");
        gtk_container_add(GTK_CONTAINER(progress), connector);
    }
}

static void resize(GtkWidget *window, GtkAllocation *area, Installer *app) {
    gboolean compact = area->height < 760 || area->width < 1080;
    GtkStyleContext *context = gtk_widget_get_style_context(window);
    if (compact) gtk_style_context_add_class(context, "compact");
    else gtk_style_context_remove_class(context, "compact");
    gtk_widget_set_visible(app->art, area->width >= 780);
    int art = area->width >= 780 ? MAX(272, (int)(area->width * .397)) : 0;
    gtk_widget_set_size_request(app->art, art, -1);
    int margin = MAX((area->width - art - 700) / 2, (int)(area->width * (compact ? .04 : .061)));
    gtk_widget_set_margin_start(app->pane, margin);
    gtk_widget_set_margin_end(app->pane, margin);
}

void build_window(Installer *app) {
    app->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app->window), "Fuji Installer");
    GdkDisplay *display = gtk_widget_get_display(app->window);
    GdkRectangle screen = {0};
    gdk_monitor_get_geometry(gdk_display_get_monitor(display, 0), &screen);
    gtk_window_set_default_size(GTK_WINDOW(app->window), MIN(1280, screen.width), MIN(800, screen.height));
    if (app->live) gtk_window_fullscreen(GTK_WINDOW(app->window));
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_resource(css, RESOURCE "installer.css");
    gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(app->window),
        GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_USER + 1);
    g_object_unref(css);
    GtkWidget *overlay = gtk_overlay_new();
    gtk_container_add(GTK_CONTAINER(app->window), overlay);
    GtkWidget *shell = box(overlay, GTK_ORIENTATION_HORIZONTAL, 0);
    app->layout = shell;
    app->art = box(shell, GTK_ORIENTATION_VERTICAL, 0);
    sidebar(app);
    app->pane = box(shell, GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(app->pane, TRUE);
    g_signal_connect(app->window, "size-allocate", G_CALLBACK(resize), app);

    GtkWidget *top = box(app->pane, GTK_ORIENTATION_HORIZONTAL, 8);
    style(top, "top");
    GtkWidget *mode = label(top, app->live ? "" : "Preview", "muted");
    gtk_widget_set_hexpand(mode, TRUE);
    app->signal = label(top, "", "symbol");
    app->status = label(top, "", "status");
    app->clock = label(top, "", "clock");

    app->scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(app->scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(app->scroll, TRUE);
    gtk_container_add(GTK_CONTAINER(app->pane), app->scroll);
    GtkWidget *content = box(app->scroll, GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_valign(content, GTK_ALIGN_CENTER);
    style(content, "content");
    app->title = label(content, "", "title");
    app->description = paragraph(content, "");
    style(app->description, "description");
    app->stack = gtk_stack_new();
    gtk_stack_set_homogeneous(GTK_STACK(app->stack), FALSE);
    gtk_container_add(GTK_CONTAINER(content), app->stack);
    for (int i = 0; i < STEPS; i++)
        app->pages[i] = box(app->stack, GTK_ORIENTATION_VERTICAL, 0);
    app->progress = box(app->stack, GTK_ORIENTATION_VERTICAL, 20);
    app->phase = paragraph(app->progress, "");
    app->message = paragraph(app->pane, "");
    style(app->message, "message");

    GtkWidget *footer = box(app->pane, GTK_ORIENTATION_HORIZONTAL, 16);
    style(footer, "footer");
    app->terminal = button(footer, "F2    Terminal", "quiet");
    GtkWidget *gap = box(footer, GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_hexpand(gap, TRUE);
    app->back = button(footer, "←   Back", "quiet");
    app->next = gtk_button_new();
    style(app->next, "primary");
    gtk_container_add(GTK_CONTAINER(footer), app->next);
    GtkWidget *line = box(app->next, GTK_ORIENTATION_HORIZONTAL, 36);
    app->action = label(line, "Continue", NULL);
    label(line, "→", "arrow");
}

static GtkWidget *field(GtkWidget *parent, const char *name, gboolean secret) {
    GtkWidget *caption = label(parent, name, "caption");
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(entry), !secret);
    gtk_entry_set_max_length(GTK_ENTRY(entry), secret ? 128 : 32);
    gtk_label_set_mnemonic_widget(GTK_LABEL(caption), entry);
    gtk_container_add(GTK_CONTAINER(parent), entry);
    return entry;
}

void build_pages(Installer *app) {
    region_init(&app->region, app->pages[REGION]);
    app->focus[REGION] = app->region.language.button;

    GtkWidget *page = app->pages[NETWORK];
    label(page, "Connection", "caption");
    app->network = paragraph(page, "");
    style(app->network, "detail");
    if (app->live) app->focus[NETWORK] = button(page, "Configure network", "secondary");
    paragraph(page, "Fuji Core is on the installation medium. Arch Linux and desktop dependencies come from Arch mirrors.");

    page = app->pages[STORAGE];
    picker_init(&app->disk, page, "Installation drive");
    app->focus[STORAGE] = app->disk.button;
    app->rescan = button(page, "Scan again", "secondary");
    app->storage = paragraph(page, "");
    style(app->storage, "storage-note");
    label(page, "Partition layout", "caption");
    GtkWidget *partitions = box(page, GTK_ORIENTATION_HORIZONTAL, 0);
    style(partitions, "partitions");
    label(partitions, "EFI    1 GiB", "efi");
    label(partitions, "Linux   ·   ext4   ·   Remaining space", "root");

    page = app->pages[ACCOUNT];
    app->focus[ACCOUNT] = app->user = field(page, "Username", FALSE);
    app->hostname = field(page, "Computer name", FALSE);
    gtk_entry_set_text(GTK_ENTRY(app->hostname), "fuji");
    app->password = field(page, "Password", TRUE);
    app->repeat = field(page, "Confirm password", TRUE);
    gtk_entry_set_input_purpose(GTK_ENTRY(app->password), GTK_INPUT_PURPOSE_PASSWORD);
    gtk_entry_set_input_purpose(GTK_ENTRY(app->repeat), GTK_INPUT_PURPOSE_PASSWORD);

    page = app->pages[REVIEW];
    const char *names[] = {"Language", "Keyboard", "Time zone", "Drive", "Account"};
    for (guint i = 0; i < G_N_ELEMENTS(names); i++) {
        GtkWidget *line = box(page, GTK_ORIENTATION_HORIZONTAL, 12);
        style(line, "review");
        label(line, names[i], "key");
        app->summary[i] = paragraph(line, "");
        gtk_widget_set_hexpand(app->summary[i], TRUE);
    }
    app->confirm = gtk_check_button_new_with_label("Use the entire selected drive for Fuji");
    style(app->confirm, "confirm");
    gtk_container_add(GTK_CONTAINER(page), app->confirm);
    app->focus[REVIEW] = app->confirm;
}
