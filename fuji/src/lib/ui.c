#include "ui.h"

static gboolean escape(GtkWidget *window, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    if (event->keyval != GDK_KEY_Escape) return FALSE;
    gtk_window_close(GTK_WINDOW(window));
    return TRUE;
}

static char *resource_text(const char *name) {
    g_autofree char *path = g_build_filename(g_get_user_data_dir(), "fuji", name, NULL);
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
    g_signal_connect_after(window, "key-press-event", G_CALLBACK(escape), NULL);
    if (!stylesheet) return window; /* Shared panel runtime already owns the screen provider. */
    g_autofree char *base = resource_text("resources/styles/base.css");
    g_autofree char *client = resource_text(stylesheet);
    g_object_set_data_full(G_OBJECT(window), "sheet", g_strconcat(base, "\n", client, NULL), g_free);
    GtkCssProvider *css = gtk_css_provider_new();
    g_object_set_data_full(G_OBJECT(window), "css", css, g_object_unref);
    gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(window), GTK_STYLE_PROVIDER(css),
                                              FUJI_STYLE_PRIORITY);
    return window;
}

void fuji_append_style(GtkWidget *window, const char *stylesheet) {
    g_autofree char *extra = resource_text(stylesheet);
    const char *sheet = g_object_get_data(G_OBJECT(window), "sheet");
    g_object_set_data_full(G_OBJECT(window), "sheet", g_strconcat(sheet, "\n", extra, NULL), g_free);
}

PangoFontDescription *fuji_face(FujiFont font, int pixels, PangoWeight weight) {
    PangoFontDescription *face = pango_font_description_new();
    pango_font_description_set_family(face, font.family);
    pango_font_description_set_weight(face, weight);
    pango_font_description_set_absolute_size(face, fuji_pixels(font, pixels) * PANGO_SCALE);
    return face;
}

static gboolean resize_text(const GMatchInfo *match, GString *rules, gpointer data) {
    const FujiTheme *theme = data;
    g_autofree char *size = g_match_info_fetch(match, 1);
    g_string_append_printf(rules, "font-size: %dpx", fuji_pixels(theme->font, atoi(size)));
    return FALSE;
}

/* Scale the original text declarations, never widget geometry, dedicated
 * symbol faces, or a previously scaled copy of the stylesheet. */
void fuji_load_css(GtkCssProvider *css, const FujiTheme *theme, const char *sheet) {
    g_autofree char *scaled = NULL;
    if (theme->font.scale != 100) {
        g_autoptr(GRegex) sizes = g_regex_new("font-size:\\s*(\\d+)px", 0, 0, NULL);
        scaled = g_regex_replace_eval(sizes, sheet, -1, 0, 0, resize_text, (gpointer)theme, NULL);
    }
    g_autofree char *rules = g_strdup_printf("%s\n@define-color accent #%s;\n"
        "* { font-family: \"%s\", \"Symbols Nerd Font\", sans-serif; }",
        scaled ? scaled : sheet, theme->accent, theme->font.family);
    g_autoptr(GError) error = NULL;
    if (!gtk_css_provider_load_from_data(css, rules, -1, &error)) g_warning("%s", error->message);
}

void fuji_style(GtkWidget *window, const FujiTheme *theme) {
    fuji_load_css(g_object_get_data(G_OBJECT(window), "css"), theme,
                  g_object_get_data(G_OBJECT(window), "sheet"));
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
