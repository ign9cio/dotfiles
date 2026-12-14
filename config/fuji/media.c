#include "control.h"
#include <playerctl/playerctl.h>

static GtkWidget *list;
static guint count;

static void update(PlayerctlPlayer *player) {
    if (!window) return;
    GtkWidget *box = g_object_get_data(G_OBJECT(player), "box");
    if (!box) return;
    g_autofree char *title = playerctl_player_get_title(player, NULL);
    g_autofree char *artist = playerctl_player_get_artist(player, NULL);
    PlayerctlPlaybackStatus playback;
    g_object_get(player, "playback-status", &playback, NULL);
    gtk_label_set_text(g_object_get_data(G_OBJECT(box), "title"), title && *title ? title : "No title");
    gtk_label_set_text(g_object_get_data(G_OBJECT(box), "artist"), artist ? artist : "");
    gtk_button_set_label(g_object_get_data(G_OBJECT(box), "play"),
                         playback == PLAYERCTL_PLAYBACK_STATUS_PLAYING ? "Pause" : "Play");
}

static void transport(GtkButton *b, PlayerctlPlayer *player) {
    const char *action = gtk_button_get_label(b);
    g_autoptr(GError) error = NULL;
    if (g_str_equal(action, "Previous")) playerctl_player_previous(player, &error);
    else if (g_str_equal(action, "Next")) playerctl_player_next(player, &error);
    else playerctl_player_play_pause(player, &error);
    status(error ? error->message : "");
}

static void appeared(PlayerctlPlayerManager *manager, PlayerctlPlayerName *name, gpointer unused G_GNUC_UNUSED) {
    if (!window) return;
    PlayerctlPlayer *player = playerctl_player_new_from_name(name, NULL);
    if (!player) return;
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_add(GTK_CONTAINER(list), box);
    g_object_set_data(G_OBJECT(player), "box", box);
    fuji_label(box, name->name, "muted");
    g_object_set_data(G_OBJECT(box), "title", caption(box, ""));
    g_object_set_data(G_OBJECT(box), "artist", caption(box, ""));
    GtkWidget *line = row(box);
    gtk_box_set_homogeneous(GTK_BOX(line), TRUE);
    button(line, "Previous", G_CALLBACK(transport), player);
    GtkWidget *play = button(line, "Play", G_CALLBACK(transport), player);
    g_object_set_data(G_OBJECT(box), "play", play);
    button(line, "Next", G_CALLBACK(transport), player);
    g_signal_connect(player, "metadata", G_CALLBACK(update), NULL);
    g_signal_connect(player, "playback-status", G_CALLBACK(update), NULL);
    playerctl_player_manager_manage_player(manager, player);
    update(player);
    gtk_widget_show_all(box);
    count++;
    status("");
    g_object_unref(player);
}

static void vanished(PlayerctlPlayerManager *m G_GNUC_UNUSED, PlayerctlPlayer *player, gpointer data G_GNUC_UNUSED) {
    if (!window) return;
    GtkWidget *box = g_object_steal_data(G_OBJECT(player), "box");
    if (!box) return;
    gtk_widget_destroy(box);
    if (!--count) status("No media players running");
}

static void build(GtkWidget *panel) {
    PlayerctlPlayerManager *manager = playerctl_player_manager_new(NULL);
    if (!manager) { status("Media service unavailable"); return; }
    list = device_list(panel);
    status("No media players running");
    g_signal_connect(manager, "name-appeared", G_CALLBACK(appeared), NULL);
    g_signal_connect(manager, "player-vanished", G_CALLBACK(vanished), NULL);
    GList *names = NULL;
    g_object_get(manager, "player-names", &names, NULL);
    for (GList *it = names; it; it = it->next) appeared(manager, it->data, NULL);
}

int main(void) {
    return control("Media", "Media", build);
}
