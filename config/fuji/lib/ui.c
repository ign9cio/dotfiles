#include "ui.h"

static gboolean escape(GtkWidget *window, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    if (event->keyval != GDK_KEY_Escape) return FALSE;
    gtk_window_close(GTK_WINDOW(window));
    return TRUE;
}

static char *stylesheet_text(const char *name) {
    g_autofree char *path = g_build_filename(g_get_user_config_dir(), "fuji", name, NULL);
    char *text = NULL;
    if (!g_file_get_contents(path, &text, NULL, NULL)) g_error("Cannot read %s", path);
    return text;
}

GtkWidget *fuji_window(GtkApplication *app, const char *title, const char *stylesheet) {
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), title);
    gtk_window_set_decorated(GTK_WINDOW(window), FALSE);
    g_signal_connect(window, "key-press-event", G_CALLBACK(escape), NULL);
    g_autofree char *base = stylesheet_text("lib/base.css");
    g_autofree char *client = stylesheet_text(stylesheet);
    g_object_set_data_full(G_OBJECT(window), "sheet", g_strconcat(base, "\n", client, NULL), g_free);
    GtkCssProvider *css = gtk_css_provider_new();
    g_object_set_data_full(G_OBJECT(window), "css", css, g_object_unref);
    gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(window), GTK_STYLE_PROVIDER(css),
                                              FUJI_STYLE_PRIORITY);
    return window;
}

void fuji_style(GtkWidget *window, const FujiTheme *theme) {
    GtkStyleContext *style = gtk_widget_get_style_context(window);
    gtk_style_context_remove_class(style, "solid");
    gtk_style_context_remove_class(style, "inlay");
    gtk_style_context_add_class(style, theme->highlight);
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
