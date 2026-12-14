#include "control.h"

static GtkWidget *options, *confirm, *question;
static const char *selected;

static void cancel(void) {
    gtk_widget_hide(confirm);
    gtk_widget_show(options);
    selected = NULL;
}

static void choose(GtkButton *button, gpointer action) {
    selected = action;
    g_autofree char *text = g_strdup_printf("%s?", gtk_button_get_label(button));
    gtk_label_set_text(GTK_LABEL(question), text);
    gtk_widget_hide(options);
    gtk_widget_show(confirm);
    gtk_widget_child_focus(confirm, GTK_DIR_TAB_FORWARD);
}

static void execute(void) {
    if (!selected) return;
    g_autoptr(GError) error = NULL;
    g_autoptr(GSubprocess) process = g_str_equal(selected, "logout") ?
        g_subprocess_new(0, &error, "hyprctl", "eval", "hl.dispatch(hl.dsp.exit())", NULL) :
        g_subprocess_new(0, &error, "systemctl", selected, NULL);
    if (process && g_subprocess_wait_check(process, NULL, &error)) gtk_window_close(GTK_WINDOW(window));
    else {
        cancel();
        status(error->message);
    }
}

static void build(GtkWidget *panel) {
    options = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_add(GTK_CONTAINER(panel), options);
    button(options, "Suspend", G_CALLBACK(choose), "suspend");
    button(options, "Log out", G_CALLBACK(choose), "logout");
    button(options, "Restart", G_CALLBACK(choose), "reboot");
    button(options, "Shut down", G_CALLBACK(choose), "poweroff");
    confirm = row(panel);
    question = caption(confirm, "");
    button(confirm, "Cancel", G_CALLBACK(cancel), NULL);
    button(confirm, "Confirm", G_CALLBACK(execute), NULL);
    gtk_widget_show_all(confirm);
    gtk_widget_hide(confirm);
    gtk_widget_set_no_show_all(confirm, TRUE);
}

int main(void) {
    return control("Session", "Session", build);
}
