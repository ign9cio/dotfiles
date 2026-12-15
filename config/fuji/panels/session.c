#include "control.h"

typedef struct {
    const char *name, *icon, *command;
    GtkWidget *tile;
} Action;

static Action actions[] = {
    {"Suspend", "󰒲", "suspend", NULL}, {"Log out", "󰍃", "logout", NULL},
    {"Restart", "󰜉", "reboot", NULL}, {"Shut down", "󰐥", "poweroff", NULL}
};
static GtkWidget *pages, *question, *symbol, *note, *back, *apply;
static Action *selected;
static GtkWidget *window;

static void cancel(void) {
    gtk_stack_set_visible_child_name(GTK_STACK(pages), "actions");
    gtk_widget_grab_focus(selected->tile);
    selected = NULL;
}

static void choose(GtkButton *button G_GNUC_UNUSED, Action *action) {
    status(window, "");
    selected = action;
    g_autofree char *text = g_strdup_printf("%s?", action->name);
    gtk_label_set_text(GTK_LABEL(question), text);
    gtk_label_set_text(GTK_LABEL(symbol), action->icon);
    gtk_label_set_text(GTK_LABEL(note), g_str_equal(action->command, "suspend") ?
                       "Keep this session open." : "Unsaved work may be lost.");
    gtk_button_set_label(GTK_BUTTON(apply), action->name);
    gtk_stack_set_visible_child_name(GTK_STACK(pages), "confirm");
    gtk_widget_grab_focus(back);
}

static void execute(void) {
    if (!selected) return;
    g_autoptr(GError) error = NULL;
    g_autoptr(GSubprocess) process = g_str_equal(selected->command, "logout") ?
        g_subprocess_new(0, &error, "hyprctl", "eval", "hl.dispatch(hl.dsp.exit())", NULL) :
        g_subprocess_new(0, &error, "systemctl", selected->command, NULL);
    if (process && g_subprocess_wait_check(process, NULL, &error)) gtk_window_close(GTK_WINDOW(window));
    else {
        cancel();
        status(window, error->message);
    }
}

static void build(GtkWidget *panel) {
    panel_header(panel, "session", 600);
    pages = gtk_stack_new();
    gtk_container_add(GTK_CONTAINER(panel), pages);
    gtk_widget_set_size_request(pages, -1, 104);
    GtkWidget *options = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(options), TRUE);
    gtk_stack_add_named(GTK_STACK(pages), options, "actions");
    for (guint i = 0; i < G_N_ELEMENTS(actions); i++) {
        Action *action = &actions[i];
        action->tile = gtk_button_new();
        gtk_container_add(GTK_CONTAINER(options), action->tile);
        GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 9);
        gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
        gtk_container_add(GTK_CONTAINER(action->tile), box);
        gtk_label_set_xalign(GTK_LABEL(fuji_label(box, action->icon, "session-icon")), .5);
        gtk_label_set_xalign(GTK_LABEL(fuji_label(box, action->name, "session-name")), .5);
        g_signal_connect(action->tile, "clicked", G_CALLBACK(choose), action);
    }
    GtkWidget *confirm = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_name(confirm, "confirmation");
    gtk_stack_add_named(GTK_STACK(pages), confirm, "confirm");
    symbol = fuji_label(confirm, "", "session-icon");
    GtkWidget *details = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_box_pack_start(GTK_BOX(confirm), details, TRUE, TRUE, 0);
    gtk_widget_set_valign(details, GTK_ALIGN_CENTER);
    question = fuji_label(details, "", "session-name");
    note = fuji_label(details, "", "muted");
    back = button(confirm, "Cancel", G_CALLBACK(cancel), NULL);
    apply = button(confirm, "Confirm", G_CALLBACK(execute), NULL);
    gtk_widget_set_valign(back, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(apply, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request(back, 92, -1);
    gtk_widget_set_size_request(apply, 110, -1);
    panel_footer(panel, "← →  Choose     Enter  Select");
    gtk_widget_show_all(panel);
    gtk_widget_grab_focus(actions[0].tile);
}

GtkWidget *session_build(GtkApplication *app) {
    selected = NULL;
    window = control(app, "Session", build);
    return window;
}
