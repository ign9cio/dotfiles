#include "installer.h"
#include <unistd.h>

static const char *descriptions[] = {
    "Choose the defaults for your new desktop.",
    "Connect to the internet to download Arch Linux.",
    "Choose a drive and how Fuji should use it.",
    "Create an administrator account. The installer and Ly use the US keyboard layout.",
    "Check your settings before installing Fuji Core.",
};

static void message(Installer *app, const char *text) {
    gtk_label_set_text(GTK_LABEL(app->message), text);
    gtk_widget_set_visible(app->message, text && *text);
}

static gboolean clock_tick(gpointer data) {
    Installer *app = data;
    const char *zone = picker_value(&app->region.zone);
    g_autoptr(GTimeZone) tz = g_time_zone_new_identifier(zone);
    g_autoptr(GDateTime) now = tz ? g_date_time_new_now(tz) : g_date_time_new_now_local();
    g_autofree char *time = g_date_time_format(now, "%H:%M");
    gtk_label_set_text(GTK_LABEL(app->clock), time);
    app->clock_timer = g_timeout_add_seconds(60 - g_date_time_get_second(now), clock_tick, app);
    return G_SOURCE_REMOVE;
}

static void zone_changed(GtkLabel *label G_GNUC_UNUSED, GParamSpec *spec G_GNUC_UNUSED, Installer *app) {
    g_source_remove(app->clock_timer);
    clock_tick(app);
}

static void connection(Installer *app) {
    NMActiveConnection *primary = app->nm ? nm_client_get_primary_connection(app->nm) : NULL;
    gboolean online = primary && nm_client_get_state(app->nm) >= NM_STATE_CONNECTED_SITE;
    gboolean wifi = primary && g_strcmp0(nm_active_connection_get_connection_type(primary),
                                         NM_SETTING_WIRELESS_SETTING_NAME) == 0;
    gtk_label_set_text(GTK_LABEL(app->signal), online ? (wifi ? "" : "󰈀") : "");
    gtk_label_set_text(GTK_LABEL(app->status), online ? "Connected" : "Offline");
    g_autofree char *name = online ? g_strdup_printf("%s    ·    Connected", nm_active_connection_get_id(primary)) : NULL;
    gtk_label_set_text(GTK_LABEL(app->network), online ? name : "No active connection");
    if (app->step == NETWORK && app->live) gtk_widget_set_sensitive(app->next, online);
}

static const char *input(GtkWidget *entry) {
    return gtk_entry_get_text(GTK_ENTRY(entry));
}

static void review(Installer *app) {
    GtkWidget *values[] = {app->region.language.label, app->region.keyboard.label,
                           app->region.zone.label, app->disk.label};
    for (guint i = 0; i < G_N_ELEMENTS(values); i++)
        gtk_label_set_text(GTK_LABEL(app->summary[i]), gtk_label_get_text(GTK_LABEL(values[i])));
    g_autofree char *account = g_strdup_printf("%s@%s", input(app->user), input(app->hostname));
    gtk_label_set_text(GTK_LABEL(app->summary[4]), account);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->confirm), FALSE);
    gtk_widget_set_visible(app->confirm, app->live);
    gtk_widget_set_sensitive(app->next, !app->live);
    storage_review(app);
}

void update_step(Installer *app, enum Step step) {
    app->step = step;
    message(app, "");
    for (int i = 0; i < STEPS; i++) {
        GtkStyleContext *ctx = gtk_widget_get_style_context(app->steps[i]);
        gtk_style_context_remove_class(ctx, "current");
        gtk_style_context_remove_class(ctx, "complete");
        if (i == (int)step) style(app->steps[i], "current");
        if (i < (int)step) style(app->steps[i], "complete");
        char number[] = {'1' + i, 0};
        gtk_label_set_text(GTK_LABEL(app->numbers[i]), i < (int)step ? "" : number);
    }
    gtk_label_set_text(GTK_LABEL(app->title), titles[step]);
    const char *description = descriptions[step];
    if (!app->live && step == ACCOUNT) description = "Try the form with a sample username and password.";
    if (!app->live && step == REVIEW) description = "Preview only. No account will be created or drive changed.";
    gtk_label_set_text(GTK_LABEL(app->description), description);
    gtk_stack_set_visible_child(GTK_STACK(app->stack), app->pages[step]);
    gtk_widget_set_visible(app->back, step != REGION);
    gtk_widget_set_sensitive(app->next, TRUE);
    gtk_label_set_text(GTK_LABEL(app->action), step == REVIEW ? (app->live ? "Install Fuji" : "Finish preview")
                                                             : "Continue");
    if (step == NETWORK) connection(app);
    if (step == STORAGE && !picker_value(&app->disk)) scan(app);
    if (step == REVIEW) review(app);
    GtkWidget *focus = app->focus[step];
    gtk_widget_grab_focus(focus && gtk_widget_get_visible(focus) && gtk_widget_is_sensitive(focus)
                          ? focus : app->next);
    gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(app->scroll)), 0);
}

static void back(Installer *app) {
    if (app->busy || app->done) return;
    if (app->step == REGION) gtk_window_close(GTK_WINDOW(app->window));
    else update_step(app, app->step - 1);
}

static void finished(GObject *source, GAsyncResult *result, gpointer data) {
    Installer *app = data;
    gboolean ok = g_subprocess_wait_check_finish(G_SUBPROCESS(source), result, NULL);
    g_clear_object(&app->job);
    app->busy = FALSE;
    app->done = TRUE;
    app->installed = ok;
    gtk_label_set_text(GTK_LABEL(app->title), ok ? "Fuji is installed" : "Installation stopped");
    gtk_label_set_text(GTK_LABEL(app->description), ok ? "Restart your computer and remove the installation medium."
        : "Press F2 to open the terminal for details.");
    if (ok) gtk_label_set_text(GTK_LABEL(app->phase), "Choose Hyprland in Ly to sign in.");
    gtk_label_set_text(GTK_LABEL(app->action), ok ? "Restart" : "Exit");
    gtk_widget_show(app->next);
    gtk_widget_grab_focus(app->next);
}

static void progress(GObject *source, GAsyncResult *result, gpointer data) {
    Installer *app = data;
    GDataInputStream *stream = G_DATA_INPUT_STREAM(source);
    g_autofree char *line = g_data_input_stream_read_line_finish_utf8(stream, result, NULL, NULL);
    if (!line) {
        g_subprocess_wait_check_async(app->job, NULL, finished, app);
        return;
    }
    gtk_label_set_text(GTK_LABEL(app->phase), line);
    g_data_input_stream_read_line_async(stream, G_PRIORITY_DEFAULT, NULL, progress, app);
}

static void prompt(Installer *app, gboolean erase);
static void stay_in_installer(Installer *app);

static void install(Installer *app) {
    if (app->plan.destructive) {
        if (!app->plan.erase) return prompt(app, TRUE);
        if (!g_str_equal(input(app->plan.erase), "ERASE")) return;
        stay_in_installer(app);
    }
    if (!app->live) {
        gtk_widget_destroy(app->window);
        return;
    }
    if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->confirm))) return;
    g_autoptr(GError) error = NULL;
    app->job = g_subprocess_new(G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE |
        G_SUBPROCESS_FLAGS_STDERR_MERGE, &error,
        BACKEND, "--install", picker_value(&app->disk), picker_value(&app->region.language),
        picker_value(&app->region.keyboard), picker_value(&app->region.zone),
        input(app->hostname), input(app->user), app->plan.spec,
        app->plan.destructive ? "ERASE" : "install", NULL);
    if (!app->job) {
        message(app, error->message);
        return;
    }
    app->busy = TRUE;
    gtk_widget_hide(app->back);
    gtk_widget_hide(app->next);
    gtk_label_set_text(GTK_LABEL(app->title), "Installing Fuji");
    gtk_label_set_text(GTK_LABEL(app->description), "Keep this computer powered on and connected.");
    gtk_stack_set_visible_child(GTK_STACK(app->stack), app->progress);
    GOutputStream *pipe = g_subprocess_get_stdin_pipe(app->job);
    g_output_stream_printf(pipe, NULL, NULL, NULL, "%s\n", input(app->password));
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->plan.encrypt)))
        g_output_stream_printf(pipe, NULL, NULL, NULL, "%s\n", input(app->plan.secret));
    g_output_stream_close(pipe, NULL, NULL);
    gtk_entry_set_text(GTK_ENTRY(app->password), "");
    gtk_entry_set_text(GTK_ENTRY(app->repeat), "");
    gtk_entry_set_text(GTK_ENTRY(app->plan.secret), "");
    gtk_entry_set_text(GTK_ENTRY(app->plan.repeat), "");
    g_autoptr(GDataInputStream) stream = g_data_input_stream_new(g_subprocess_get_stdout_pipe(app->job));
    g_data_input_stream_read_line_async(stream, G_PRIORITY_DEFAULT, NULL, progress, app);
}

static void next(Installer *app) {
    if (app->busy || !gtk_widget_get_sensitive(app->next)) return;
    if (app->done) {
        if (app->installed)
            g_spawn_command_line_async("systemctl reboot", NULL);
        else gtk_window_close(GTK_WINDOW(app->window));
        return;
    }
    switch (app->step) {
    case REGION:
        if (!picker_value(&app->region.language) || !app->region.keys || !picker_value(&app->region.zone))
            return message(app, "Choose a valid language, keyboard layout and time zone.");
        break;
    case STORAGE:
        if (!picker_value(&app->disk)) return message(app, "Select an installation drive first.");
        return storage_validate(app);
    case ACCOUNT:
        if (!g_regex_match_simple("^[a-z][a-z0-9_-]{0,31}$", input(app->user), 0, 0)
            || g_str_equal(input(app->user), "root"))
            return message(app, "Start the username with a lowercase letter. Use lowercase letters, digits, - or _.");
        if (!g_regex_match_simple("^[a-z0-9]([a-z0-9-]{0,30}[a-z0-9])?$", input(app->hostname), 0, 0))
            return message(app, "Use lowercase letters and digits, with optional hyphens between them.");
        if (g_utf8_strlen(input(app->password), -1) < 8) return message(app, "Use at least 8 characters for the password.");
        if (!g_str_equal(input(app->password), input(app->repeat))) return message(app, "The passwords do not match.");
        break;
    case REVIEW:
        return install(app);
    default:
        break;
    }
    update_step(app, app->step + 1);
}

static void terminal(Installer *app) {
    g_autoptr(GError) error = NULL;
    if (!g_spawn_command_line_async(app->live ? "foot" : "kitty", &error)) message(app, error->message);
}

static void configure(Installer *app) {
    g_autoptr(GError) error = NULL;
    if (!g_spawn_command_line_async("foot nmtui", &error)) message(app, error->message);
}

static gboolean keyboard(GtkWidget *window, GdkEventKey *event, Installer *app) {
    GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(window));
    if (app->exit_prompt) {
        if (event->keyval == GDK_KEY_Escape)
            gtk_button_clicked(GTK_BUTTON(app->stay));
        else if (event->keyval == GDK_KEY_Tab || event->keyval == GDK_KEY_ISO_Left_Tab) {
            gboolean reverse = event->keyval == GDK_KEY_ISO_Left_Tab;
            GtkWidget *order[] = {app->stay, app->plan.erase, app->exit_button};
            int i = focus == app->stay ? 0 : focus == app->plan.erase ? 1 : 2;
            do i = (i + (reverse ? 2 : 1)) % 3;
            while (!order[i] || !gtk_widget_is_sensitive(order[i]));
            gtk_widget_grab_focus(order[i]);
        }
        else if (event->keyval == GDK_KEY_Return || event->keyval == GDK_KEY_KP_Enter)
            gtk_button_clicked(GTK_BUTTON(GTK_IS_BUTTON(focus) ? focus : app->stay));
        else return FALSE;
        return TRUE;
    }
    if (gtk_grab_get_current() || (focus && gtk_widget_get_ancestor(focus, GTK_TYPE_POPOVER))) return FALSE;
    guint key = event->keyval;
    gboolean alt = event->state & GDK_MOD1_MASK;
    if (key == GDK_KEY_F2) terminal(app);
    else if ((key == GDK_KEY_q && (event->state & GDK_SUPER_MASK)) ||
             (key == GDK_KEY_Escape && app->done)) gtk_window_close(GTK_WINDOW(window));
    else if (key == GDK_KEY_Escape || (alt && key == GDK_KEY_Left)) back(app);
    else if (alt && key == GDK_KEY_Right && app->step < REVIEW) next(app);
    else if ((key == GDK_KEY_Return || key == GDK_KEY_KP_Enter) && GTK_IS_BUTTON(focus)) {
        if (gtk_widget_is_sensitive(focus)) gtk_button_clicked(GTK_BUTTON(focus));
    } else if ((key == GDK_KEY_Return || key == GDK_KEY_KP_Enter) && GTK_IS_ENTRY(focus)) {
        if ((app->step == ACCOUNT && focus != app->repeat) || app->step == STORAGE)
            gtk_widget_child_focus(window, GTK_DIR_TAB_FORWARD);
        else next(app);
    } else return FALSE;
    return TRUE;
}

static void stay_in_installer(Installer *app) {
    gtk_widget_destroy(app->exit_prompt);
    app->exit_prompt = NULL;
    app->plan.erase = NULL;
    gtk_widget_set_sensitive(app->layout, TRUE);
    if (app->prior_focus) gtk_widget_grab_focus(app->prior_focus);
    g_clear_object(&app->prior_focus);
}

static gboolean confirm_close(GtkWidget *window G_GNUC_UNUSED, GdkEvent *event G_GNUC_UNUSED, Installer *app) {
    if (app->busy) return TRUE;
    if (app->done) return FALSE;

    if (!app->exit_prompt) prompt(app, FALSE);
    return TRUE;
}

static void erase_changed(GtkWidget *entry, Installer *app) {
    gtk_widget_set_sensitive(app->exit_button, g_str_equal(input(entry), "ERASE"));
}

static void prompt(Installer *app, gboolean erase) {
    GtkWidget *window = app->window;
    g_set_object(&app->prior_focus, gtk_window_get_focus(GTK_WINDOW(window)));
    gtk_widget_set_sensitive(app->layout, FALSE);
    app->exit_prompt = gtk_event_box_new();
    style(app->exit_prompt, "exit-scrim");
    gtk_overlay_add_overlay(GTK_OVERLAY(gtk_bin_get_child(GTK_BIN(window))), app->exit_prompt);
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_halign(card, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(card, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(app->exit_prompt), card);
    style(card, "exit-card");
    atk_object_set_role(gtk_widget_get_accessible(card), ATK_ROLE_DIALOG);
    const char *title = erase ? (app->live ? "Apply destructive changes?" : "Preview · Erase confirmation")
                              : "Exit Fuji Installer?";
    atk_object_set_name(gtk_widget_get_accessible(card), title);
    label(card, title, "exit-title");
    if (erase) {
        GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
        gtk_widget_set_size_request(scroll, 484, 214);
        gtk_container_add(GTK_CONTAINER(card), scroll);
        g_autofree char *text = g_strdup_printf("%s\n\n%s",
            gtk_label_get_text(GTK_LABEL(app->summary[3])), app->plan.summary);
        GtkWidget *details = label(scroll, text, "muted");
        gtk_label_set_line_wrap(GTK_LABEL(details), TRUE);
        gtk_label_set_line_wrap_mode(GTK_LABEL(details), PANGO_WRAP_WORD_CHAR);
        gtk_label_set_max_width_chars(GTK_LABEL(details), 1);
        label(card, "Type ERASE to confirm. This cannot be undone.", NULL);
        app->plan.erase = gtk_entry_new();
        gtk_entry_set_placeholder_text(GTK_ENTRY(app->plan.erase), "ERASE");
        gtk_container_add(GTK_CONTAINER(card), app->plan.erase);
    } else label(card, "Your setup choices will be lost.", "muted");
    GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_container_add(GTK_CONTAINER(card), buttons);
    app->stay = gtk_button_new_with_label(erase ? "Go back" : "Stay in installer");
    style(app->stay, "primary");
    app->exit_button = gtk_button_new_with_label(erase ? (app->live ? "Erase and install Fuji" : "Finish preview")
                                                      : "Exit to shell");
    gtk_container_add(GTK_CONTAINER(buttons), app->stay);
    gtk_container_add(GTK_CONTAINER(buttons), app->exit_button);
    g_signal_connect_swapped(app->stay, "clicked", G_CALLBACK(stay_in_installer), app);
    if (erase) {
        gtk_widget_set_sensitive(app->exit_button, FALSE);
        g_signal_connect(app->plan.erase, "changed", G_CALLBACK(erase_changed), app);
        g_signal_connect_swapped(app->exit_button, "clicked", G_CALLBACK(install), app);
    } else g_signal_connect_swapped(app->exit_button, "clicked", G_CALLBACK(gtk_widget_destroy), window);
    gtk_widget_show_all(app->exit_prompt);
    gtk_widget_grab_focus(app->stay);
}

int main(int argc, char **argv) {
    Installer app = {0};
    app.live = argc == 2 && g_str_equal(argv[1], "--live");
    if (argc != 1 && !app.live) {
        g_printerr("Usage: fuji-installer [--live]\n");
        return 2;
    }
    if (app.live && (geteuid() || !g_file_test("/run/archiso", G_FILE_TEST_IS_DIR) ||
                     !g_file_test(BACKEND, G_FILE_TEST_IS_EXECUTABLE))) {
        g_printerr("Live installation requires the Fuji installation medium.\n");
        return 1;
    }
    gtk_init(&argc, &argv);
    if (g_strcmp0(g_getenv("WLR_RENDERER"), "pixman") == 0)
        g_object_set(gtk_settings_get_default(), "gtk-enable-animations", FALSE, NULL);
    build_window(&app);
    build_pages(&app);
    app.nm = nm_client_new(NULL, NULL);
    if (app.nm) {
        g_signal_connect_swapped(app.nm, "notify::state", G_CALLBACK(connection), &app);
        g_signal_connect_swapped(app.nm, "notify::primary-connection", G_CALLBACK(connection), &app);
    }
    g_signal_connect(app.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    g_signal_connect(app.window, "delete-event", G_CALLBACK(confirm_close), &app);
    g_signal_connect(app.window, "key-press-event", G_CALLBACK(keyboard), &app);
    g_signal_connect_swapped(app.back, "clicked", G_CALLBACK(back), &app);
    g_signal_connect_swapped(app.next, "clicked", G_CALLBACK(next), &app);
    g_signal_connect_swapped(app.terminal, "clicked", G_CALLBACK(terminal), &app);
    g_signal_connect_swapped(app.rescan, "clicked", G_CALLBACK(scan), &app);
    g_signal_connect(app.region.zone.label, "notify::label", G_CALLBACK(zone_changed), &app);
    if (app.live) g_signal_connect_swapped(app.focus[NETWORK], "clicked", G_CALLBACK(configure), &app);
    gtk_widget_show_all(app.window);
    gtk_widget_set_visible(app.rescan, app.live);
    g_object_bind_property(app.confirm, "active", app.next, "sensitive", G_BINDING_DEFAULT);
    connection(&app);
    clock_tick(&app);
    update_step(&app, REGION);
    gtk_main();
    g_free(app.plan.spec);
    g_free(app.plan.summary);
    g_clear_object(&app.prior_focus);
    g_clear_object(&app.nm);
    g_object_unref(app.wallpaper);
    if (app.art_cache) cairo_surface_destroy(app.art_cache);
    region_clear(&app.region);
    return 0;
}
