#include "settings.h"

GtkWidget *window;
static GtkWidget *stack, *search, *banner, *close_hint;
static GtkWidget *nav[PAGE_COUNT], *panels[PAGE_COUNT], *messages[PAGE_COUNT];
static GtkWidget *shortcut_hint;
static SettingsPage current;

static const struct {
    const char *id, *title, *icon, *keywords;
    void (*build)(GtkWidget *);
} pages[] = {
    {"overview", "Overview", "󰕮", "quick stay awake do not disturb dnd", overview_page},
    {"network", "Network", "󰤨", "wifi wi-fi ethernet interfaces saved", network_page},
    {"bluetooth", "Bluetooth", "󰂯", "devices pair discovery", bluetooth_page},
    {"audio", "Sound", "󰕾", "audio volume input output microphone mixer profiles", audio_page},
    {"power", "Battery & power", "󰁹", "health charge saver profiles", power_page},
    {"appearance", "Appearance", "󰸉", "wallpaper themes palette accent font text size typography", appearance_page},
    {"shell", "Shell", "󰍹", "bar clock date drawers lock idle clipboard screenshot osd notifications", shell_page},
    {"shortcuts", "Shortcuts", "󰌌", "keyboard bindings", shortcuts_page},
};

static void select_page(SettingsPage page);

static const char *const hints[PAGE_COUNT] = {
    [OVERVIEW] = "Ctrl K  Search     Alt ← →  Pages",
    [NETWORK_PAGE] = "1–3  Sections     ↑ ↓  Navigate     Enter  Select",
    [BLUETOOTH_PAGE] = "Tab  Navigate     Enter  Select",
    [AUDIO_PAGE] = "Tab  Navigate     ← →  Level     1–4  Sections",
    [POWER_PAGE] = "← →  Choose profile     Enter  Apply",
    [APPEARANCE] = "Tab  Controls     ← ↑ ↓ →  Preview theme     Enter  Apply",
    [SHELL] = "Tab  Navigate     Space  Select",
    [SHORTCUTS] = "Ctrl K  Search settings     Alt ← →  Pages",
};

GtkWidget *settings_column(GtkWidget *parent, int spacing) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, spacing);
    gtk_container_add(GTK_CONTAINER(parent), box);
    return box;
}

void settings_style(GtkWidget *widget, const char *name) {
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), name);
}

GtkWidget *settings_group(GtkWidget *parent, const char *title) {
    GtkWidget *group = settings_column(parent, GROUP_GAP);
    settings_style(group, "settings-group");
    fuji_label(group, title, "group-title");
    return group;
}

void page_status(SettingsPage page, const char *message) {
    if (!window) return;
    gtk_label_set_text(GTK_LABEL(messages[page]), message);
    gtk_widget_set_visible(messages[page], *message != 0);
}

static void navigate(GtkButton *button G_GNUC_UNUSED, gpointer data) {
    select_page(GPOINTER_TO_UINT(data));
}

GtkWidget *settings_link_to(GtkWidget *parent, SettingsPage page, const char *title) {
    g_autofree char *label = NULL;
    if (!title) label = g_strdup_printf("%s   %s    󰅂", pages[page].icon, pages[page].title);
    GtkWidget *link = button(parent, title ? title : label, G_CALLBACK(navigate), GUINT_TO_POINTER(page));
    settings_style(link, "jump");
    gtk_label_set_xalign(GTK_LABEL(gtk_bin_get_child(GTK_BIN(link))), 0);
    return link;
}

void appearance_hint(gboolean picking) {
    if (current != APPEARANCE) return;
    gtk_label_set_text(GTK_LABEL(shortcut_hint),
                       picking ? "← ↑ ↓ →  Preview font     Enter  Apply font" : hints[APPEARANCE]);
    gtk_label_set_text(GTK_LABEL(close_hint), picking ? "Esc  Cancel" : "Esc  Close");
}

static void restyle(const FujiTheme *theme) {
    fuji_style(window, theme);
    settings_artwork(theme->id, banner, shell_preview);
    gtk_label_set_text(GTK_LABEL(overview_controls.theme_title), theme->title);
    appearance_theme(theme);
}

static void load_page(SettingsPage page) {
    if (panels[page]) return;
    GtkWidget *panel = panels[page] = gtk_box_new(GTK_ORIENTATION_VERTICAL, SECTION_GAP);
    gtk_stack_add_named(GTK_STACK(stack), panel, pages[page].id);
    fuji_label(panel, pages[page].title, "settings-title");
    messages[page] = fuji_label(NULL, "", "muted");
    gtk_label_set_ellipsize(GTK_LABEL(messages[page]), PANGO_ELLIPSIZE_END);
    gtk_widget_set_no_show_all(messages[page], TRUE);
    settings_style(panel, "control-panel");
    pages[page].build(panel);
    gtk_container_add(GTK_CONTAINER(panel), messages[page]);
    gtk_widget_show_all(panel);
}

static void select_page(SettingsPage page) {
    gtk_entry_set_text(GTK_ENTRY(search), "");
    if (page == OVERVIEW)
        for (SettingsPage i = NETWORK_PAGE; i <= POWER_PAGE; i++) load_page(i);
    load_page(page);
    gtk_widget_show_all(overview_controls.profiles);
    gtk_style_context_remove_class(gtk_widget_get_style_context(nav[current]), "active");
    current = page;
    gtk_label_set_text(GTK_LABEL(shortcut_hint), hints[page]);
    gtk_label_set_text(GTK_LABEL(close_hint), "Esc  Close");
    settings_style(nav[page], "active");
    gtk_stack_set_visible_child(GTK_STACK(stack), panels[page]);
    gtk_style_context_remove_class(gtk_widget_get_style_context(window), "keyboard");
    if (page == APPEARANCE) appearance_focus();
    else if (page == AUDIO_PAGE || page == NETWORK_PAGE)
        gtk_widget_child_focus(panels[page], GTK_DIR_TAB_FORWARD);
    else gtk_window_set_focus(GTK_WINDOW(window), NULL);
}

static void filter(GtkEntry *entry) {
    g_autofree char *query = g_ascii_strdown(gtk_entry_get_text(entry), -1);
    for (int i = 0; i < PAGE_COUNT; i++) {
        g_autofree char *title = g_ascii_strdown(pages[i].title, -1);
        gtk_widget_set_visible(nav[i], strstr(title, query) || strstr(pages[i].keywords, query));
    }
}

static void first_match(void) {
    for (int i = 0; i < PAGE_COUNT; i++)
        if (gtk_widget_get_visible(nav[i])) { select_page(i); return; }
}

static gboolean keys(GtkWidget *widget G_GNUC_UNUSED, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    if (current == APPEARANCE && !gtk_widget_has_focus(search) &&
        !(event->state & gtk_accelerator_get_default_mod_mask()) && appearance_key(event->keyval))
        return TRUE;
    if (event->state & GDK_CONTROL_MASK && event->keyval == GDK_KEY_k) gtk_widget_grab_focus(search);
    else if ((event->state & GDK_MOD1_MASK) && (event->keyval == GDK_KEY_Left || event->keyval == GDK_KEY_Right))
        select_page((current + (event->keyval == GDK_KEY_Left ? PAGE_COUNT-1 : 1)) % PAGE_COUNT);
    else return FALSE;
    return TRUE;
}

void settings_build(GtkApplication *app) {
    window = fuji_window(app, "Fuji Settings", "resources/styles/controls.css");
    fuji_append_style(window, "resources/styles/monitor.css");
    g_signal_connect(window, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    gtk_window_set_default_size(GTK_WINDOW(window), 1000, 700);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_widget_destroyed), &window);
    g_signal_connect(window, "key-press-event", G_CALLBACK(keys), NULL);
    GtkWidget *layout = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(window), layout);
    GtkWidget *navigation = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(navigation), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(layout), navigation);
    GtkWidget *side = settings_column(navigation, 5);
    gtk_widget_set_name(side, "sidebar");
    GtkWidget *overlay = gtk_overlay_new();
    gtk_container_add(GTK_CONTAINER(side), overlay);
    banner = settings_banner(202, 101);
    gtk_container_add(GTK_CONTAINER(overlay), banner);
    GtkWidget *title = fuji_label(NULL, "Fuji Settings", "brand");
    gtk_widget_set_valign(title, GTK_ALIGN_END);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), title);
    search = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(search), 16);
    gtk_entry_set_placeholder_text(GTK_ENTRY(search), "Search settings");
    gtk_container_add(GTK_CONTAINER(side), search);
    for (int i = 0; i < PAGE_COUNT; i++) {
        if (i == APPEARANCE)
            gtk_container_add(GTK_CONTAINER(side), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
        g_autofree char *name = g_strdup_printf("%s   %s", pages[i].icon, pages[i].title);
        nav[i] = settings_link_to(side, i, name);
    }
    g_signal_connect(search, "changed", G_CALLBACK(filter), NULL);
    g_signal_connect(search, "activate", G_CALLBACK(first_match), NULL);
    GtkWidget *content = settings_column(layout, 0);
    gtk_widget_set_hexpand(content, TRUE);
    /* Let smaller windows and enlarged text overflow without resizing on page changes. */
    GtkWidget *viewport = gtk_scrolled_window_new(NULL, NULL);
    gtk_box_pack_start(GTK_BOX(content), viewport, TRUE, TRUE, 0);
    stack = gtk_stack_new();
    gtk_widget_set_name(stack, "settings-pages");
    gtk_stack_set_homogeneous(GTK_STACK(stack), FALSE);
    gtk_container_add(GTK_CONTAINER(viewport), stack);
    GtkWidget *footer = row(content);
    settings_style(footer, "control-footer");
    gtk_widget_set_name(footer, "settings-footer");
    shortcut_hint = fuji_label(footer, "", "muted");
    gtk_label_set_ellipsize(GTK_LABEL(shortcut_hint), PANGO_ELLIPSIZE_END);
    gtk_widget_set_hexpand(shortcut_hint, TRUE);
    close_hint = fuji_label(footer, "Esc  Close", "muted");
    load_page(OVERVIEW);
    load_page(SHELL);
    fuji_watch_theme(G_OBJECT(window), restyle);
    gtk_widget_show_all(layout);
    select_page(OVERVIEW);
}

gboolean settings_open(const char *id) {
    for (int i = 0; i < PAGE_COUNT; i++) {
        if (!g_str_equal(id, pages[i].id)) continue;
        if (current == (SettingsPage)i && gtk_window_is_active(GTK_WINDOW(window)) && gtk_widget_get_visible(window)) {
            gtk_widget_hide(window);
            return TRUE;
        }
        select_page(i);
        gtk_window_present(GTK_WINDOW(window));
        return TRUE;
    }
    return FALSE;
}
