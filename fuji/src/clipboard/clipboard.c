#include "clip.h"
#include "ui.h"
#include "preferences.h"

enum { ROWS = 5, BYTE_LIMIT = 32 * 1024 * 1024 };
static GPtrArray *history, *matches;
static guint limit = 100, selected, offset;
static gsize total;
static GtkWidget *window, *layout, *list, *preview, *entry, *hint, *count, *help;
static GtkWidget *buttons[ROWS], *icons[ROWS], *names[ROWS], *pins[ROWS], *ages[ROWS];
static gboolean expanded, navigated;
static char accent[8];

static Clip *current(void) {
    return selected < matches->len ? matches->pdata[selected] : NULL;
}

static void display(void) {
    if (preview) gtk_widget_destroy(preview);
    preview = clip_preview(current(), expanded, accent);
    gtk_widget_set_size_request(preview, expanded ? 728 : 241, -1);
    gtk_box_pack_start(GTK_BOX(layout), preview, TRUE, TRUE, 0);
    gtk_box_reorder_child(GTK_BOX(layout), preview, 0);
    gtk_widget_show_all(preview);
    gtk_widget_set_visible(list, !expanded);
    if (selected < offset) offset = selected;
    if (selected >= offset + ROWS) offset = selected - ROWS + 1;
    offset = MIN(offset, matches->len > ROWS ? matches->len - ROWS : 0);
    gint64 now = g_get_monotonic_time();
    for (guint i = 0; i < ROWS; i++) {
        gboolean valid = offset + i < matches->len;
        gtk_widget_set_opacity(buttons[i], valid ? 1 : 0);
        gtk_widget_set_sensitive(buttons[i], valid);
        if (!valid) continue;
        Clip *item = matches->pdata[i + offset];
        GtkStyleContext *style = gtk_widget_get_style_context(buttons[i]);
        if (navigated && i + offset == selected) gtk_style_context_add_class(style, "selected");
        else gtk_style_context_remove_class(style, "selected");
        gtk_label_set_text(GTK_LABEL(icons[i]), item->icon);
        gtk_label_set_text(GTK_LABEL(names[i]), item->summary);
        gtk_label_set_text(GTK_LABEL(pins[i]), item->pinned ? "󰐃" : "");
        gint64 minutes = (now - item->time) / (60 * G_USEC_PER_SEC);
        g_autofree char *age = minutes >= 60 ? g_strdup_printf("%ld hr", (long)minutes / 60) :
                               minutes ? g_strdup_printf("%ld min", (long)minutes) : g_strdup("Now");
        gtk_label_set_text(GTK_LABEL(ages[i]), age);
    }
    g_autofree char *text = g_strdup_printf("%u %s", matches->len, matches->len == 1 ? "item" : "items");
    gtk_label_set_text(GTK_LABEL(count), text);
    gtk_label_set_text(GTK_LABEL(help), current() && current()->pinned ?
                       "Enter  Copy    Ctrl P  Unpin    Del  Remove" : "Enter  Copy    Ctrl P  Pin    Del  Remove");
}

static void search(void) {
    g_autofree char *query = g_utf8_casefold(gtk_entry_get_text(GTK_ENTRY(entry)), -1);
    gtk_widget_set_visible(hint, !*query);
    g_ptr_array_set_size(matches, 0);
    for (guint i = 0; i < history->len; i++) {
        Clip *clip = history->pdata[i];
        if (strstr(clip->search, query)) g_ptr_array_add(matches, clip);
    }
    selected = offset = 0;
    navigated = FALSE;
    display();
}

static void remove_item(guint index) {
    Clip *clip = history->pdata[index];
    total -= g_bytes_get_size(clip->bytes);
    g_ptr_array_remove_index(history, index);
}

static void trim_history(void) {
    for (int i = history->len - 1; i >= 0 && (history->len > limit || total > BYTE_LIMIT); i--)
        if (!((Clip *)history->pdata[i])->pinned) remove_item(i);
    if (gtk_widget_get_visible(window)) search();
}

static void preferences_changed(void) {
    const char *value = g_getenv("FUJI_CLIPBOARD_LIMIT");
    int count = preference("clipboard", value ? atoi(value) : 100);
    limit = CLAMP(count, 1, 500);
    trim_history();
}

static void received(const char *mime, GBytes *bytes) {
    Clip *clip = NULL;
    for (guint i = 0; i < history->len; i++) {
        Clip *existing = history->pdata[i];
        if (g_bytes_equal(existing->bytes, bytes) && g_str_equal(existing->mime, mime)) {
            clip = g_ptr_array_steal_index(history, i);
            break;
        }
    }
    if (!clip) {
        clip = clip_new(mime, bytes);
        if (!clip) return;
        total += g_bytes_get_size(bytes);
    }
    clip->time = g_get_monotonic_time();
    g_ptr_array_insert(history, 0, clip);
    trim_history();
}

static void copied(GObject *source, GAsyncResult *result, gpointer data G_GNUC_UNUSED) {
    if (!g_subprocess_communicate_finish(G_SUBPROCESS(source), result, NULL, NULL, NULL) ||
        !g_subprocess_get_successful(G_SUBPROCESS(source)))
        g_warning("Could not restore the selection");
}

static void copy(void) {
    Clip *clip = current();
    if (!clip) return;
    const char *mime = g_str_equal(clip->mime, "UTF8_STRING") ? "text/plain;charset=utf-8" : clip->mime;
    g_autoptr(GSubprocess) child = g_subprocess_new(G_SUBPROCESS_FLAGS_STDIN_PIPE, NULL,
                                                    "wl-copy", "--type", mime, NULL);
    if (!child) return;
    g_subprocess_communicate_async(child, clip->bytes, NULL, copied, NULL);
    gtk_widget_hide(window);
}

static void clicked(GtkButton *button G_GNUC_UNUSED, gpointer index) {
    selected = offset + GPOINTER_TO_UINT(index);
    copy();
}

static void navigate(int direction) {
    if (!matches->len) return;
    guint next = CLAMP((int)selected + direction, 0, (int)matches->len - 1);
    if (navigated && selected == next) return;
    selected = navigated ? next : direction > 0 ? 0 : matches->len - 1;
    navigated = TRUE;
    display();
}

static gboolean key(GtkWidget *widget G_GNUC_UNUSED, GdkEventKey *event) {
    guint k = gdk_keyval_to_lower(event->keyval);
    gboolean ctrl = event->state & GDK_CONTROL_MASK;
    if (k == GDK_KEY_Up || k == GDK_KEY_Down) navigate(k == GDK_KEY_Up ? -1 : 1);
    else if (k == GDK_KEY_Return || k == GDK_KEY_KP_Enter) copy();
    else if (ctrl && k == GDK_KEY_p && current() && navigated) {
        current()->pinned = !current()->pinned;
        display();
    } else if (k == GDK_KEY_Delete && current() && navigated) {
        guint index;
        if (g_ptr_array_find(history, current(), &index)) remove_item(index);
        g_ptr_array_remove_index(matches, selected);
        if (selected && selected == matches->len) selected--;
        if (!matches->len) expanded = FALSE;
        display();
    } else if (ctrl && k == GDK_KEY_f) {
        expanded = FALSE;
        display();
        gtk_widget_grab_focus(entry);
        gtk_editable_select_region(GTK_EDITABLE(entry), 0, -1);
    } else if (k == GDK_KEY_space && current() &&
               (expanded || event->state & GDK_SHIFT_MASK || !gtk_entry_get_text_length(GTK_ENTRY(entry)))) {
        expanded = !expanded;
        display();
        if (!expanded) gtk_widget_grab_focus(entry);
    } else if (k == GDK_KEY_Page_Up || k == GDK_KEY_Page_Down) {
        g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(preview));
        GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment(children->data);
        double delta = gtk_adjustment_get_page_increment(adj);
        gtk_adjustment_set_value(adj, gtk_adjustment_get_value(adj) + (k == GDK_KEY_Page_Up ? -delta : delta));
    } else return FALSE;
    return TRUE;
}

static gboolean scroll(GtkWidget *widget G_GNUC_UNUSED, GdkEventScroll *event) {
    if (event->direction == GDK_SCROLL_UP || event->delta_y < 0) navigate(-1);
    if (event->direction == GDK_SCROLL_DOWN || event->delta_y > 0) navigate(1);
    return TRUE;
}

static void restyle(const FujiTheme *theme) {
    g_snprintf(accent, sizeof(accent), "#%s", theme->accent);
    fuji_style(window, theme);
    if (preview) display();
}

static void hidden(void) {
    if (preview) gtk_widget_destroy(preview);
    preview = NULL;
    g_ptr_array_set_size(matches, 0);
}

static void startup(GtkApplication *app) {
    history = g_ptr_array_new_with_free_func((GDestroyNotify)clip_free);
    matches = g_ptr_array_new();
    g_autofree char *path = g_build_filename(g_get_user_data_dir(), "fuji", "resources", "icons", NULL);
    gtk_icon_theme_prepend_search_path(gtk_icon_theme_get_default(), path);
    g_object_set(gtk_settings_get_default(), "gtk-icon-theme-name", "Fuji", NULL);
    window = fuji_window(app, "Fuji clipboard", "resources/styles/clipboard.css");
    watch_preferences(G_OBJECT(window), preferences_changed);
    gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
    gtk_widget_set_size_request(window, 728, 369);
    layout = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(window), layout);
    list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(list, FALSE);
    gtk_widget_set_name(list, "history");
    gtk_box_pack_end(GTK_BOX(layout), list, FALSE, FALSE, 0);
    GtkWidget *head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(list), head);
    fuji_label(head, "Clipboard", "heading");
    count = fuji_label(NULL, "", "muted");
    gtk_box_pack_end(GTK_BOX(head), count, FALSE, FALSE, 0);
    entry = gtk_entry_new();
    GtkWidget *search_box = gtk_overlay_new();
    gtk_container_add(GTK_CONTAINER(list), search_box);
    gtk_entry_set_icon_from_icon_name(GTK_ENTRY(entry), GTK_ENTRY_ICON_PRIMARY, "edit-find-symbolic");
    gtk_container_add(GTK_CONTAINER(search_box), entry);
    hint = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_name(hint, "hint");
    fuji_label(hint, "Search clipboard", "muted");
    gtk_box_pack_end(GTK_BOX(hint), fuji_label(NULL, "Ctrl F", "muted"), FALSE, FALSE, 0);
    gtk_overlay_add_overlay(GTK_OVERLAY(search_box), hint);
    gtk_overlay_set_overlay_pass_through(GTK_OVERLAY(search_box), hint, TRUE);
    for (guint i = 0; i < ROWS; i++) {
        buttons[i] = gtk_button_new();
        gtk_widget_set_can_focus(buttons[i], FALSE);
        gtk_container_add(GTK_CONTAINER(list), buttons[i]);
        GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_container_add(GTK_CONTAINER(buttons[i]), row);
        icons[i] = fuji_label(row, "", "glyph");
        names[i] = fuji_label(row, "", NULL);
        gtk_label_set_ellipsize(GTK_LABEL(names[i]), PANGO_ELLIPSIZE_END);
        gtk_label_set_max_width_chars(GTK_LABEL(names[i]), 1);
        gtk_widget_set_hexpand(names[i], TRUE);
        pins[i] = fuji_label(row, "", "pinned");
        ages[i] = fuji_label(row, "", "muted");
        g_signal_connect(buttons[i], "clicked", G_CALLBACK(clicked), GUINT_TO_POINTER(i));
    }
    GtkWidget *foot = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_name(foot, "help");
    gtk_container_add(GTK_CONTAINER(list), foot);
    help = fuji_label(foot, "", "muted");
    gtk_box_pack_end(GTK_BOX(foot), fuji_label(NULL, "Esc  Close", "muted"), FALSE, FALSE, 0);
    fuji_watch_theme(G_OBJECT(window), restyle);
    g_signal_connect(window, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(window, "hide", G_CALLBACK(hidden), NULL);
    g_signal_connect(window, "key-press-event", G_CALLBACK(key), NULL);
    g_signal_connect(entry, "changed", G_CALLBACK(search), NULL);
    gtk_widget_add_events(list, GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
    g_signal_connect(list, "scroll-event", G_CALLBACK(scroll), NULL);
    gtk_widget_show_all(layout);
    clip_watch(received);
}

static void activate(void) {
    if (gtk_widget_get_visible(window)) {
        gtk_widget_hide(window);
        return;
    }
    expanded = FALSE;
    if (gtk_entry_get_text_length(GTK_ENTRY(entry))) gtk_entry_set_text(GTK_ENTRY(entry), "");
    else search();
    gtk_widget_grab_focus(entry);
    gtk_window_present(GTK_WINDOW(window));
}

static void toggle(GSimpleAction *action G_GNUC_UNUSED, GVariant *args G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    activate();
}

int main(int argc, char **argv) {
    g_set_prgname("fuji-clipboard");
    g_autoptr(GtkApplication) app = gtk_application_new("local.fuji.Clipboard", G_APPLICATION_DEFAULT_FLAGS);
    const GActionEntry actions[] = {{.name = "toggle", .activate = toggle}};
    g_action_map_add_action_entries(G_ACTION_MAP(app), actions, G_N_ELEMENTS(actions), NULL);
    g_signal_connect(app, "startup", G_CALLBACK(startup), NULL);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    if (argc == 2 && g_str_equal(argv[1], "--serve")) {
        g_application_set_flags(G_APPLICATION(app), G_APPLICATION_IS_SERVICE);
        g_application_hold(G_APPLICATION(app));
    }
    return g_application_run(G_APPLICATION(app), 1, argv);
}
