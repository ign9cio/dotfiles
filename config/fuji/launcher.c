/* Reuse six visible rows, even for a large app catalog. */
#include "ui.h"
#include <gio/gdesktopappinfo.h>

#define ROWS 6

typedef struct {
    GAppInfo *info;
    GdkPixbuf *icon;
    gboolean loaded;
    char *name, *terms;
    int rank;
} App;

static GtkWidget *window, *entry, *portrait, *caption, *message;
static GtkWidget *buttons[ROWS], *icons[ROWS], *labels[ROWS];
static GPtrArray *apps, *matches;
static int selected, offset;
static GdkPixbuf *photo;
static unsigned crop;
static gboolean resident, focused;
static GAppInfoMonitor *catalog;

static void free_app(gpointer data) {
    App *app = data;
    g_object_unref(app->info);
    g_clear_object(&app->icon);
    g_free(app->name);
    g_free(app->terms);
    g_free(app);
}

static void index_apps(void) {
    apps = g_ptr_array_new_with_free_func(free_app);
    matches = g_ptr_array_new();
    g_autolist(GAppInfo) list = g_app_info_get_all();
    for (GList *it = list; it; it = it->next) {
        GAppInfo *info = it->data;
        if (!g_app_info_should_show(info)) continue;
        App *app = g_new0(App, 1);
        app->info = g_object_ref(info);
        app->name = g_utf8_casefold(g_app_info_get_display_name(info), -1);
        const char *const *words = g_desktop_app_info_get_keywords(G_DESKTOP_APP_INFO(info));
        g_autofree char *keywords = words ? g_strjoinv(" ", (char **)words) : NULL;
        g_autofree char *terms = g_strjoin(" ", g_app_info_get_name(info),
                                           g_app_info_get_executable(info), keywords, NULL);
        app->terms = g_utf8_casefold(terms, -1);
        g_ptr_array_add(apps, app);
    }
}

static int rank_app(App *app, const char *query) {
    if (!*query || g_str_equal(app->name, query)) return 0;
    if (g_str_has_prefix(app->name, query)) return 1;
    if (strstr(app->name, query)) return 2;
    if (strstr(app->terms, query)) return 3;
    /* Match abbreviated names such as "ffx" in Firefox. */
    const char *p = app->name;
    for (const char *q = query; *q; q = g_utf8_next_char(q)) {
        p = g_utf8_strchr(p, -1, g_utf8_get_char(q));
        if (!p) return -1;
        p = g_utf8_next_char(p);
    }
    return 4 + g_utf8_strlen(app->name, -1);
}

static int compare(gconstpointer a, gconstpointer b) {
    const App *left = *(App *const *)a, *right = *(App *const *)b;
    if (left->rank != right->rank) return left->rank - right->rank;
    return g_utf8_collate(left->name, right->name);
}

static void display(void) {
    int count = matches->len;
    offset = CLAMP(offset, selected - ROWS + 1, selected);
    gtk_widget_set_visible(message, !count);
    for (int i = 0; i < ROWS; i++) {
        int n = offset + i;
        gtk_widget_set_visible(buttons[i], n < count);
        if (n >= count) continue;
        App *app = matches->pdata[n];
        GtkStyleContext *style = gtk_widget_get_style_context(buttons[i]);
        if (n == selected) gtk_style_context_add_class(style, "selected");
        else gtk_style_context_remove_class(style, "selected");
        if (g_object_get_data(G_OBJECT(buttons[i]), "app") == app) continue;
        g_object_set_data(G_OBJECT(buttons[i]), "app", app);
        gtk_label_set_text(GTK_LABEL(labels[i]), g_app_info_get_display_name(app->info));
        if (!app->loaded) {
            app->icon = fuji_icon(g_app_info_get_icon(app->info), 21);
            app->loaded = TRUE;
        }
        GtkStack *slot = GTK_STACK(icons[i]);
        if (app->icon)
            gtk_image_set_from_pixbuf(GTK_IMAGE(gtk_stack_get_child_by_name(slot, "image")), app->icon);
        gtk_stack_set_visible_child_name(slot, app->icon ? "image" : "fallback");
    }
}

static void search(GtkEntry *input, gpointer data G_GNUC_UNUSED) {
    g_autofree char *query = g_utf8_casefold(gtk_entry_get_text(input), -1);
    g_strstrip(query);
    g_ptr_array_set_size(matches, 0);
    for (guint i = 0; i < apps->len; i++) {
        App *app = apps->pdata[i];
        app->rank = rank_app(app, query);
        if (app->rank >= 0) g_ptr_array_add(matches, app);
    }
    g_ptr_array_sort(matches, compare);
    selected = offset = 0;
    display();
}

static void reindex(GAppInfoMonitor *monitor G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    for (int i = 0; i < ROWS; i++) g_object_set_data(G_OBJECT(buttons[i]), "app", NULL);
    g_ptr_array_unref(matches);
    g_ptr_array_unref(apps);
    index_apps();
    search(GTK_ENTRY(entry), NULL);
}

static void dismiss(void) {
    focused = FALSE;
    if (resident) gtk_widget_hide(window);
    else gtk_widget_destroy(window);
}

static void launch(int n) {
    if (n >= (int)matches->len) return;
    App *app = matches->pdata[n];
    GdkDisplay *display = gtk_widget_get_display(window);
    g_autoptr(GdkAppLaunchContext) context = gdk_display_get_app_launch_context(display);
    gdk_app_launch_context_set_timestamp(context, gtk_get_current_event_time());
    g_autoptr(GError) error = NULL;
    if (g_app_info_launch(app->info, NULL, G_APP_LAUNCH_CONTEXT(context), &error))
        dismiss();
    else
        gdk_display_beep(display);
    if (error) g_warning("Cannot launch %s: %s", app->name, error->message);
}

static void clicked(GtkButton *button G_GNUC_UNUSED, gpointer data) {
    launch(offset + GPOINTER_TO_INT(data));
}

static void move(int delta) {
    int count = matches->len;
    if (!count) return;
    selected = CLAMP(selected + delta, 0, count - 1);
    display();
}

static gboolean key(GtkWidget *widget G_GNUC_UNUSED, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    switch (event->keyval) {
        case GDK_KEY_Return: case GDK_KEY_KP_Enter: launch(selected); break;
        case GDK_KEY_Tab: case GDK_KEY_Down: move(1); break;
        case GDK_KEY_ISO_Left_Tab: case GDK_KEY_Up: move(-1); break;
        case GDK_KEY_Page_Down: move(ROWS); break;
        case GDK_KEY_Page_Up: move(-ROWS); break;
        default: return FALSE;
    }
    return TRUE;
}

static gboolean scroll(GtkWidget *widget G_GNUC_UNUSED, GdkEventScroll *event, gpointer data G_GNUC_UNUSED) {
    if (event->direction == GDK_SCROLL_UP || event->delta_y < 0) move(-1);
    if (event->direction == GDK_SCROLL_DOWN || event->delta_y > 0) move(1);
    return TRUE;
}

static gboolean paint(GtkWidget *widget, cairo_t *cr, gpointer data G_GNUC_UNUSED) {
    int height = gtk_widget_get_allocated_height(widget);
    if (photo) {
        cairo_save(cr);
        cairo_scale(cr, height / 664., height / 664.);
        gdk_cairo_set_source_pixbuf(cr, photo, -2. * crop, 0);
        cairo_paint(cr);
        cairo_restore(cr);
    }
    cairo_pattern_t *fade = cairo_pattern_create_linear(0, height * .5, 0, height);
    cairo_pattern_add_color_stop_rgba(fade, 0, .02, .02, .06, 0);
    cairo_pattern_add_color_stop_rgba(fade, 1, .02, .02, .06, .9);
    cairo_set_source(cr, fade);
    cairo_paint(cr);
    cairo_pattern_destroy(fade);
    return TRUE;
}

static void restyle(const FujiTheme *theme) {
    fuji_style(window, theme);
    gtk_label_set_text(GTK_LABEL(caption), theme->title);
    crop = theme->crop;
    g_autofree char *path = g_strdup_printf("%s/fuji/views/%s.jpg", g_get_user_config_dir(), theme->id);
    g_clear_object(&photo);
    photo = gdk_pixbuf_new_from_file_at_scale(path, -1, 664, TRUE, NULL);
    gtk_widget_queue_draw(portrait);
}

static gboolean focus_changed(GtkWidget *widget G_GNUC_UNUSED, GdkEventFocus *event,
                              gpointer data G_GNUC_UNUSED) {
    if (event->in) focused = TRUE;
    else if (focused && gtk_widget_get_visible(window)) dismiss();
    return FALSE;
}

static void startup(GtkApplication *app, gpointer data G_GNUC_UNUSED) {
    index_apps();
    window = fuji_window(app, "Fuji launcher", "launcher.css");
    gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(window), box);
    GtkWidget *cover = gtk_overlay_new();
    gtk_container_add(GTK_CONTAINER(box), cover);
    portrait = gtk_drawing_area_new();
    gtk_widget_set_size_request(portrait, 201, 332);
    g_signal_connect(portrait, "draw", G_CALLBACK(paint), NULL);
    gtk_container_add(GTK_CONTAINER(cover), portrait);
    caption = fuji_label(NULL, "", "caption");
    gtk_widget_set_halign(caption, GTK_ALIGN_START);
    gtk_widget_set_valign(caption, GTK_ALIGN_END);
    gtk_overlay_add_overlay(GTK_OVERLAY(cover), caption);

    GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_name(list, "apps");
    gtk_container_add(GTK_CONTAINER(box), list);
    entry = gtk_entry_new();
    gtk_entry_set_icon_from_icon_name(GTK_ENTRY(entry), GTK_ENTRY_ICON_PRIMARY, "edit-find-symbolic");
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Search applications");
    gtk_container_add(GTK_CONTAINER(list), entry);
    message = fuji_label(list, "No applications found", "muted");
    for (int i = 0; i < ROWS; i++) {
        buttons[i] = gtk_button_new();
        gtk_widget_set_can_focus(buttons[i], FALSE);
        gtk_container_add(GTK_CONTAINER(list), buttons[i]);
        GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
        gtk_container_add(GTK_CONTAINER(buttons[i]), row);
        icons[i] = gtk_stack_new();
        gtk_stack_add_named(GTK_STACK(icons[i]), gtk_image_new(), "image");
        gtk_stack_add_named(GTK_STACK(icons[i]), fuji_label(NULL, "󰀻", "glyph"), "fallback");
        gtk_container_add(GTK_CONTAINER(row), icons[i]);
        labels[i] = fuji_label(row, "", NULL);
        gtk_label_set_ellipsize(GTK_LABEL(labels[i]), PANGO_ELLIPSIZE_END);
        g_signal_connect(buttons[i], "clicked", G_CALLBACK(clicked), GINT_TO_POINTER(i));
    }
    fuji_watch_theme(G_OBJECT(window), restyle);
    catalog = g_app_info_monitor_get();
    g_signal_connect(catalog, "changed", G_CALLBACK(reindex), NULL);
    if (resident) g_signal_connect(window, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(window, "focus-in-event", G_CALLBACK(focus_changed), NULL);
    g_signal_connect(window, "focus-out-event", G_CALLBACK(focus_changed), NULL);
    g_signal_connect(entry, "changed", G_CALLBACK(search), NULL);
    g_signal_connect(window, "key-press-event", G_CALLBACK(key), NULL);
    gtk_widget_add_events(window, GDK_SCROLL_MASK);
    g_signal_connect(window, "scroll-event", G_CALLBACK(scroll), NULL);
    gtk_widget_show_all(box);
    search(GTK_ENTRY(entry), NULL);
}

static void activate(GtkApplication *app G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    if (gtk_widget_get_visible(window)) {
        dismiss();
        return;
    }
    gtk_entry_set_text(GTK_ENTRY(entry), "");
    focused = FALSE;
    selected = offset = 0;
    display();
    gtk_widget_grab_focus(entry);
    gtk_window_present(GTK_WINDOW(window));
}

static void toggle(GSimpleAction *action G_GNUC_UNUSED, GVariant *args G_GNUC_UNUSED, gpointer data) {
    activate(data, NULL);
}

int main(int argc, char **argv) {
    g_set_prgname("fuji-launcher");
    resident = argc == 2 && g_str_equal(argv[1], "--serve");
    g_autoptr(GtkApplication) app = gtk_application_new("local.fuji.Launcher", G_APPLICATION_DEFAULT_FLAGS);
    const GActionEntry actions[] = {{.name = "toggle", .activate = toggle}};
    g_action_map_add_action_entries(G_ACTION_MAP(app), actions, G_N_ELEMENTS(actions), app);
    g_signal_connect(app, "startup", G_CALLBACK(startup), NULL);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    if (resident) {
        g_application_set_flags(G_APPLICATION(app), G_APPLICATION_IS_SERVICE);
        g_application_hold(G_APPLICATION(app));
    }
    int status = g_application_run(G_APPLICATION(app), 1, argv);
    g_clear_object(&catalog);
    g_clear_pointer(&matches, g_ptr_array_unref);
    g_clear_pointer(&apps, g_ptr_array_unref);
    g_clear_object(&photo);
    return status;
}
