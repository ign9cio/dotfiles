#include "control.h"
#include <playerctl/playerctl.h>
#include <libsoup/soup.h>

typedef struct {
    PlayerctlPlayer *player;
    char *name;
    PlayerctlPlaybackStatus playback;
    GtkWidget *title, *artist, *state, *play;
} Player;

static GtkWidget *window, *list, *pages, *counter, *cover;
static PlayerctlPlayerManager *manager;
static GList *players;
static Player *primary;
static GCancellable *loading;
static char *art_uri;

/* Read and scale just the featured player's artwork away from the GTK loop. */
static void load_cover(GTask *task, gpointer source G_GNUC_UNUSED, gpointer data, GCancellable *cancel) {
    const char *uri = data;
    g_autoptr(GInputStream) input = NULL;
    g_autoptr(SoupSession) session = NULL;
    if (g_str_has_prefix(uri, "file://")) {
        g_autoptr(GFile) file = g_file_new_for_uri(uri);
        if (g_file_query_file_type(file, G_FILE_QUERY_INFO_NONE, cancel) == G_FILE_TYPE_REGULAR)
            input = G_INPUT_STREAM(g_file_read(file, cancel, NULL));
    } else if (g_str_has_prefix(uri, "https://")) {
        session = soup_session_new_with_options("timeout", 6, NULL);
        g_autoptr(SoupMessage) msg = soup_message_new("GET", uri);
        if (msg) input = soup_session_send(session, msg, cancel, NULL);
    }
    GdkPixbuf *image = input ? gdk_pixbuf_new_from_stream_at_scale(input, 124, 124, TRUE, cancel, NULL) : NULL;
    g_task_return_pointer(task, image, g_object_unref);
}

static void loaded(GObject *image, GAsyncResult *result, gpointer data G_GNUC_UNUSED) {
    GTask *task = G_TASK(result);
    g_autoptr(GdkPixbuf) pixbuf = g_task_propagate_pointer(task, NULL);
    if (window && pixbuf && g_task_get_cancellable(task) == loading)
        gtk_image_set_from_pixbuf(GTK_IMAGE(image), pixbuf);
}

static void artwork(Player *p) {
    g_autoptr(GVariant) metadata = NULL;
    g_object_get(p->player, "metadata", &metadata, NULL);
    const char *uri = NULL;
    if (metadata) g_variant_lookup(metadata, "mpris:artUrl", "&s", &uri);
    if (!g_strcmp0(uri, art_uri)) return;
    g_cancellable_cancel(loading);
    g_clear_object(&loading);
    g_free(art_uri);
    art_uri = g_strdup(uri);
    gtk_image_set_from_icon_name(GTK_IMAGE(cover), "audio-x-generic-symbolic", GTK_ICON_SIZE_DIALOG);
    if (!uri || !*uri) return;
    loading = g_cancellable_new();
    g_autoptr(GTask) task = g_task_new(cover, loading, loaded, NULL);
    g_task_set_task_data(task, g_strdup(uri), g_free);
    g_task_run_in_thread(task, load_cover);
}

static void transport(GtkButton *b, Player *p) {
    g_autoptr(GError) error = NULL;
    int action = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(b), "action"));
    if (action < 0) playerctl_player_previous(p->player, &error);
    else if (action > 0) playerctl_player_next(p->player, &error);
    else playerctl_player_play_pause(p->player, &error);
    status(window, error ? error->message : "");
}

static void update_row(Player *p) {
    g_autofree char *title = playerctl_player_get_title(p->player, NULL);
    g_autofree char *artist = playerctl_player_get_artist(p->player, NULL);
    gtk_label_set_text(GTK_LABEL(p->title), title && *title ? title : "No title");
    gtk_widget_set_tooltip_text(p->title, title);
    gboolean playing = p->playback == PLAYERCTL_PLAYBACK_STATUS_PLAYING;
    gtk_button_set_label(GTK_BUTTON(p->play), playing ? "󰏤" : "");
    gtk_widget_set_tooltip_text(p->play, playing ? "Pause" : "Play");
    GtkStyleContext *css = gtk_widget_get_style_context(p->state);
    gtk_style_context_remove_class(css, playing ? "muted" : "highlight");
    gtk_style_context_add_class(css, playing ? "highlight" : "muted");
    gtk_label_set_text(GTK_LABEL(p->state), playing ? "󰎈  Playing" :
                       p->playback == PLAYERCTL_PLAYBACK_STATUS_PAUSED ? "Paused" : "Stopped");
    if (p == primary) {
        gtk_label_set_text(GTK_LABEL(p->artist), artist ? artist : "");
        artwork(p);
    }
}

static void player_row(Player *p) {
    gboolean featured = p == primary;
    GtkWidget *line = row(list);
    gtk_widget_set_name(line, featured ? "featured" : "secondary");
    if (featured) {
        cover = gtk_image_new_from_icon_name("audio-x-generic-symbolic", GTK_ICON_SIZE_DIALOG);
        gtk_widget_set_size_request(cover, 124, 124);
        gtk_widget_set_name(cover, "cover");
        gtk_container_add(GTK_CONTAINER(line), cover);
    }
    GtkWidget *details = gtk_box_new(GTK_ORIENTATION_VERTICAL, featured ? 8 : 5);
    gtk_widget_set_valign(details, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(line), details, TRUE, TRUE, 0);
    GtkWidget *info = row(details);
    g_autofree char *icon = g_ascii_strdown(p->name, -1);
    const char *source = gtk_icon_theme_has_icon(gtk_icon_theme_get_default(), icon) ? icon : "multimedia-player-symbolic";
    gtk_container_add(GTK_CONTAINER(info), gtk_image_new_from_icon_name(source, GTK_ICON_SIZE_MENU));
    GtkWidget *name = caption(info, p->name);
    gtk_style_context_add_class(gtk_widget_get_style_context(name), "muted");
    p->state = fuji_label(info, "", NULL);
    p->title = caption(details, "");
    gtk_widget_set_name(p->title, "track");
    if (featured) p->artist = caption(details, "");
    GtkWidget *controls = row(featured ? details : line);
    gtk_widget_set_valign(controls, GTK_ALIGN_CENTER);
    const char *icons[] = {"󰒮", "", "󰒭"};
    const char *hints[] = {"Previous", "Play", "Next"};
    for (int i = 0; i < 3; i++) {
        GtkWidget *b = button(controls, icons[i], G_CALLBACK(transport), p);
        g_object_set_data(G_OBJECT(b), "action", GINT_TO_POINTER(i - 1));
        gtk_widget_set_tooltip_text(b, hints[i]);
        gtk_widget_set_size_request(b, featured ? 50 : 42, -1);
        if (i == 1) p->play = b;
    }
    if (featured) gtk_style_context_add_class(gtk_widget_get_style_context(p->play), "active");
    update_row(p);
}

static void render(void) {
    g_cancellable_cancel(loading);
    g_clear_object(&loading);
    g_clear_pointer(&art_uri, g_free);
    empty_box(list);
    guint count = g_list_length(players);
    g_autofree char *text = g_strdup_printf("%u player%s", count, count == 1 ? "" : "s");
    gtk_label_set_text(GTK_LABEL(counter), count ? text : "");
    gtk_stack_set_visible_child_name(GTK_STACK(pages), count ? "players" : "empty");
    if (!count) return;
    player_row(primary);
    for (GList *it = players; it; it = it->next)
        if (it->data != primary) player_row(it->data);
    gtk_widget_show_all(list);
}

static Player *preferred(void) {
    for (GList *it = players; it; it = it->next) {
        Player *p = it->data;
        if (p->playback == PLAYERCTL_PLAYBACK_STATUS_PLAYING) return p;
    }
    return NULL;
}

static void update(PlayerctlPlayer *player) {
    if (!window) return;
    Player *p = g_object_get_data(G_OBJECT(player), "view");
    if (!p) return;
    PlayerctlPlaybackStatus before = p->playback;
    g_object_get(player, "playback-status", &p->playback, NULL);
    Player *old = primary;
    if (before != p->playback && p->playback == PLAYERCTL_PLAYBACK_STATUS_PLAYING) primary = p;
    if (primary == p && p->playback != PLAYERCTL_PLAYBACK_STATUS_PLAYING) {
        Player *next = preferred();
        if (next) primary = next;
    }
    if (old != primary) render();
    else update_row(p);
}

static void appeared(PlayerctlPlayerManager *manager, PlayerctlPlayerName *name, gpointer initial_batch) {
    if (!window) return;
    PlayerctlPlayer *player = playerctl_player_new_from_name(name, NULL);
    if (!player) return;
    Player *p = g_new0(Player, 1);
    p->player = player;
    p->name = g_strdup(name->name);
    g_object_get(player, "playback-status", &p->playback, NULL);
    g_object_set_data(G_OBJECT(player), "view", p);
    players = g_list_append(players, p);
    if (!primary || p->playback == PLAYERCTL_PLAYBACK_STATUS_PLAYING) primary = p;
    g_signal_connect(player, "metadata", G_CALLBACK(update), NULL);
    g_signal_connect(player, "playback-status", G_CALLBACK(update), NULL);
    playerctl_player_manager_manage_player(manager, player);
    g_object_unref(player);
    if (!initial_batch) render();
}

static void vanished(PlayerctlPlayerManager *m G_GNUC_UNUSED, PlayerctlPlayer *player, gpointer data G_GNUC_UNUSED) {
    if (!window) return;
    Player *p = g_object_steal_data(G_OBJECT(player), "view");
    if (!p) return;
    players = g_list_remove(players, p);
    if (p == primary) {
        primary = preferred();
        if (!primary && players) primary = players->data;
    }
    g_free(p->name);
    g_free(p);
    render();
}

static void build(GtkWidget *panel) {
    window = gtk_widget_get_toplevel(panel);
    counter = fuji_label(panel_header(panel, "media", 578), "", "muted");
    manager = playerctl_player_manager_new(NULL);
    if (!manager) { status(window, "Media service unavailable"); return; }
    pages = gtk_stack_new();
    gtk_container_add(GTK_CONTAINER(panel), pages);
    gtk_stack_add_named(GTK_STACK(pages), empty_state("audio-x-generic-symbolic", "No media players running", 56, NULL), "empty");
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_stack_add_named(GTK_STACK(pages), box, "players");
    list = device_list(box);
    gtk_widget_set_size_request(gtk_widget_get_ancestor(list, GTK_TYPE_SCROLLED_WINDOW), -1, 252);
    panel_footer(panel, "Tab  Controls     Space  Activate");
    gtk_widget_show_all(panel);
    g_signal_connect(manager, "name-appeared", G_CALLBACK(appeared), NULL);
    g_signal_connect(manager, "player-vanished", G_CALLBACK(vanished), NULL);
    GList *names = NULL;
    g_object_get(manager, "player-names", &names, NULL);
    for (GList *it = names; it; it = it->next) appeared(manager, it->data, GINT_TO_POINTER(1));
    render();
}

static void closed(void) {
    window = NULL;
    g_cancellable_cancel(loading);
    g_clear_object(&loading);
    g_clear_pointer(&art_uri, g_free);
    for (GList *it = players; it; it = it->next) {
        Player *p = it->data;
        g_signal_handlers_disconnect_by_func(p->player, update, NULL);
        g_object_set_data(G_OBJECT(p->player), "view", NULL);
        g_free(p->name);
        g_free(p);
    }
    g_clear_pointer(&players, g_list_free);
    primary = NULL;
    if (manager) g_signal_handlers_disconnect_by_data(manager, NULL);
    g_clear_object(&manager);
}

GtkWidget *media_build(GtkApplication *app) {
    GtkWidget *widget = control(app, "Media", build);
    g_signal_connect(widget, "destroy", G_CALLBACK(closed), NULL);
    return widget;
}
