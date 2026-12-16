#include "installer.h"

static const char *modes[] = {"whole", "alongside", "manual"};

static GtkWidget *add(GtkWidget *parent, GtkWidget *child) {
    gtk_container_add(GTK_CONTAINER(parent), child);
    return child;
}

static GtkWidget *line(GtkWidget *parent) {
    return add(parent, gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8));
}

static GtkWidget *combo(GtkWidget *parent, const char *name, const char **items) {
    GtkWidget *widget = add(parent, gtk_combo_box_text_new());
    atk_object_set_name(gtk_widget_get_accessible(widget), name);
    for (int i = 0; items[i]; i += 2)
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(widget), items[i], items[i + 1]);
    gtk_combo_box_set_active(GTK_COMBO_BOX(widget), 0);
    gtk_widget_set_hexpand(widget, TRUE);
    return widget;
}

static GtkWidget *note(GtkWidget *parent) {
    GtkWidget *widget = label(parent, "", "muted");
    gtk_label_set_line_wrap(GTK_LABEL(widget), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(widget), 1);
    return widget;
}

static void update_options(Storage *p) {
    gboolean manual = p->mode == 2;
    gtk_widget_set_visible(p->parts, manual);
    gtk_widget_set_visible(p->undo, manual);
    gtk_widget_set_visible(p->space, p->mode != 0);
    gtk_spin_button_set_range(GTK_SPIN_BUTTON(p->amount), 0, manual ? p->total_gib : p->free_gib);
    gtk_widget_set_visible(p->secrets, gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(p->encrypt)));
    const char *notes[] = {
        "Erase all partitions. Create a 1 GiB EFI partition and use the rest for Linux.",
        "Keep existing partitions. Create EFI and Linux in one free extent. No resizing.",
        "Keep existing partitions by default. Missing /boot and / are created in free space."
    };
    gtk_label_set_text(GTK_LABEL(p->note), notes[p->mode]);
    for (int i = 0; i < 3; i++) {
        GtkStyleContext *ctx = gtk_widget_get_style_context(p->tabs[i]);
        if (i == p->mode) gtk_style_context_add_class(ctx, "selected-mode");
        else gtk_style_context_remove_class(ctx, "selected-mode");
    }
}

static void choose_mode(GtkWidget *widget, Storage *p) {
    for (int i = 0; i < 3; i++) if (p->tabs[i] == widget) p->mode = i;
    update_options(p);
}

static void clear_rows(GtkWidget *parent) {
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(parent));
    for (GList *l = children; l; l = l->next) gtk_widget_destroy(l->data);
}

static void reset(Storage *p) {
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->amount), 0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->home), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(p->fs), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(p->swap), 0);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(p->encrypt), FALSE);
    gtk_entry_set_text(GTK_ENTRY(p->secret), "");
    gtk_entry_set_text(GTK_ENTRY(p->repeat), "");
    g_autoptr(GList) rows = gtk_container_get_children(GTK_CONTAINER(p->parts));
    for (GList *l = rows; l; l = l->next)
        gtk_combo_box_set_active(g_object_get_data(l->data, "action"), 0);
    update_options(p);
}

static gboolean partition_map(GtkWidget *widget, cairo_t *cr, Installer *app) {
    if (!app->disk.selected) return FALSE;
    const char *info = g_object_get_data(G_OBJECT(app->disk.selected), "partitions");
    g_auto(GStrv) fields = g_strsplit(info, "\t", -1);
    double ratio = gtk_widget_get_allocated_width(widget) / g_ascii_strtod(fields[0], NULL);
    cairo_set_source_rgb(cr, .22, .21, .22);
    cairo_paint(cr);
    for (int i = 2; fields[i]; i++) {
        g_auto(GStrv) part = g_strsplit(fields[i], ":", 4);
        double start = g_ascii_strtod(part[3], NULL);
        if (start < 0) continue;
        if (g_str_equal(part[2], "vfat")) cairo_set_source_rgb(cr, .80, .65, .66);
        else if (g_str_equal(part[2], "ntfs")) cairo_set_source_rgb(cr, .64, .73, .84);
        else cairo_set_source_rgb(cr, .66, .77, .69);
        cairo_rectangle(cr, start * ratio, 0, MAX(1., g_ascii_strtod(part[1], NULL) * ratio - 1),
                        gtk_widget_get_allocated_height(widget));
        cairo_fill(cr);
    }
    return FALSE;
}

static void selected(Installer *app) {
    Storage *p = &app->plan;
    clear_rows(p->parts);
    gtk_widget_hide(p->options);
    if (!app->disk.selected) return;
    const char *info = g_object_get_data(G_OBJECT(app->disk.selected), "partitions");
    if (!info) return;
    g_auto(GStrv) fields = g_strsplit(info, "\t", -1);
    double total = g_ascii_strtod(fields[0], NULL);
    const char *actions[] = {"keep","Keep", "boot","Reuse /boot", "home","Keep /home",
                             "root","Format /", "delete","Delete", NULL};
    for (int i = 2; fields[i]; i++) {
        g_auto(GStrv) part = g_strsplit(fields[i], ":", 4);
        double size = g_ascii_strtod(part[1], NULL);
        g_autofree char *name = g_strdup_printf("#%s   %s   %.2f GiB", part[0], part[2], size / (1u<<30));
        GtkWidget *row = line(p->parts);
        GtkWidget *item = label(row, name, "muted");
        gtk_label_set_ellipsize(GTK_LABEL(item), PANGO_ELLIPSIZE_END);
        gtk_widget_set_hexpand(item, TRUE);
        GtkWidget *action = combo(row, name, actions);
        g_object_set_data(G_OBJECT(row), "action", action);
        g_object_set_data_full(G_OBJECT(row), "number", g_strdup(part[0]), g_free);
    }
    gtk_widget_queue_draw(p->map);
    const char *drive = g_object_get_data(G_OBJECT(app->disk.selected), "detail");
    double free_gib = g_ascii_strtod(fields[1], NULL)/(1u<<30);
    g_autofree char *details = g_strdup_printf("%s\n%d partitions   ·   Largest GPT gap: %.2f GiB",
        drive, (int)g_strv_length(fields)-2, free_gib);
    gtk_label_set_text(GTK_LABEL(app->storage), details);
    p->total_gib = total/(1u<<30);
    p->free_gib = free_gib;
    gtk_spin_button_set_range(GTK_SPIN_BUTTON(p->home), 0, total/(1u<<30));
    p->mode = fields[2] ? 1 : 0;
    gtk_widget_show_all(p->options);
    reset(p);
}

static GtkWidget *secret(GtkWidget *parent, const char *text) {
    GtkWidget *entry = add(parent, gtk_entry_new());
    gtk_entry_set_visibility(GTK_ENTRY(entry), FALSE);
    gtk_entry_set_max_length(GTK_ENTRY(entry), 128);
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), text);
    return entry;
}

void storage_init(Installer *app) {
    Storage *p = &app->plan;
    GtkWidget *page = app->pages[STORAGE];
    style(page, "storage-page");
    p->options = add(page, gtk_box_new(GTK_ORIENTATION_VERTICAL, 10));
    p->map = add(p->options, gtk_drawing_area_new());
    gtk_widget_set_size_request(p->map, -1, 10);
    gtk_widget_set_tooltip_text(p->map, "Current GPT: FAT · rose, NTFS · blue, other · green, free · gray");
    g_signal_connect(p->map, "draw", G_CALLBACK(partition_map), app);
    GtkWidget *tabs = line(p->options);
    const char *names[] = {"Entire disk", "Alongside", "Manual"};
    for (int i = 0; i < 3; i++) {
        p->tabs[i] = add(tabs, gtk_button_new_with_label(names[i]));
        gtk_widget_set_hexpand(p->tabs[i], TRUE);
        g_signal_connect(p->tabs[i], "clicked", G_CALLBACK(choose_mode), p);
    }
    p->note = note(p->options);
    p->parts = add(p->options, gtk_box_new(GTK_ORIENTATION_VERTICAL, 4));
    p->undo = add(p->options, gtk_button_new_with_label("Undo partition edits"));
    g_signal_connect_swapped(p->undo, "clicked", G_CALLBACK(reset), p);
    p->space = add(p->options, gtk_box_new(GTK_ORIENTATION_VERTICAL, 0));
    GtkWidget *allocation = line(p->space);
    label(allocation, "Allocate GiB (0 = largest gap)", "muted");
    p->amount = add(allocation, gtk_spin_button_new_with_range(0, 1, 1));
    gtk_widget_set_hexpand(p->amount, TRUE);
    GtkWidget *slider = add(p->space, gtk_scale_new(GTK_ORIENTATION_HORIZONTAL,
        gtk_spin_button_get_adjustment(GTK_SPIN_BUTTON(p->amount))));
    gtk_scale_set_draw_value(GTK_SCALE(slider), FALSE);
    gtk_range_set_round_digits(GTK_RANGE(slider), 0);
    GtkWidget *row = line(p->options);
    const char *filesystems[] = {"ext4","ext4", "btrfs","Btrfs", NULL};
    const char *swap[] = {"zram","zram", "none","No swap", "file","4 GiB file", "partition","4 GiB partition", NULL};
    p->fs = combo(row, "Linux filesystem", filesystems);
    label(row, "Swap", "muted");
    p->swap = combo(row, "Swap", swap);
    row = line(p->options);
    label(row, "New /home · GiB (0 = none)", "muted");
    p->home = add(row, gtk_spin_button_new_with_range(0, 1, 1));
    gtk_widget_set_hexpand(p->home, TRUE);
    p->encrypt = add(p->options, gtk_check_button_new_with_label("Encrypt Linux with LUKS2"));
    p->secrets = add(p->options, gtk_box_new(GTK_ORIENTATION_VERTICAL, 6));
    p->secret = secret(p->secrets, "Disk passphrase · 8–128 characters · US keyboard");
    p->repeat = secret(p->secrets, "Confirm disk passphrase");
    g_signal_connect_swapped(p->encrypt, "toggled", G_CALLBACK(update_options), p);
    g_signal_connect_swapped(app->disk.label, "notify::label", G_CALLBACK(selected), app);
    p->blocked = note(page);
}

// The preview runs only the bundled sample and planner, never host inventory.
static GSubprocess *launch(Installer *app, const char *command, const char *disk, const char *spec) {
    GSubprocessFlags flags = G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_PIPE;
    if (app->live) return g_subprocess_new(flags, NULL, BACKEND, command, disk, spec, NULL);
    g_autoptr(GBytes) bytes = g_resources_lookup_data(RESOURCE "storage.py", 0, NULL);
    g_autofree char *script = g_strndup(g_bytes_get_data(bytes, NULL), g_bytes_get_size(bytes));
    return g_subprocess_new(flags, NULL, "python3", "-c", script, command, disk, spec, NULL);
}

static void completed(GObject *source, GAsyncResult *result, gpointer data) {
    Installer *app = data;
    Storage *p = &app->plan;
    GSubprocess *proc = G_SUBPROCESS(source);
    g_autofree char *out = NULL, *err = NULL;
    app->scanning = FALSE;
    gtk_widget_set_sensitive(app->rescan, TRUE);
    gtk_widget_set_sensitive(p->options, TRUE);
    gtk_widget_set_sensitive(app->disk.button, TRUE);
    if (!g_subprocess_communicate_utf8_finish(proc, result, &out, &err, NULL) ||
        !g_subprocess_get_successful(proc)) {
        gtk_label_set_text(GTK_LABEL(app->storage), err && *err ? g_strstrip(err) : "Storage check failed.");
        return;
    }
    if (p->spec) {
        char *summary = strchr(out, '\n');
        if (!summary) return;
        *summary++ = 0;
        p->destructive = g_str_equal(out, "ERASE");
        g_free(p->summary);
        p->summary = g_strdup(g_strstrip(summary));
        if (app->step == STORAGE && !app->exit_prompt) update_step(app, ACCOUNT);
        return;
    }
    g_auto(GStrv) lines = g_strsplit(out, "\n", -1);
    g_autoptr(GString) blocked = g_string_new("");
    int count = 0;
    for (int i = 0; lines[i]; i++) {
        g_auto(GStrv) fields = g_strsplit(lines[i], "\t", 3);
        if (!fields[0] || !fields[1]) continue;
        if (g_str_equal(fields[0], "-")) {
            g_string_append_printf(blocked, "\nUnavailable: %s", fields[1]);
        } else if (fields[2]) {
            // Keep the picker compact but always show serial and health below it.
            g_auto(GStrv) desc = g_strsplit(fields[1], " · ", 4);
            g_autofree char *brief = g_strjoin(" · ", desc[0], desc[1], desc[2], NULL);
            picker_add(&app->disk, fields[0], brief);
            GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(app->disk.list), count++);
            g_object_set_data_full(G_OBJECT(row), "terms", g_strdup(fields[1]), g_free);
            g_object_set_data_full(G_OBJECT(row), "partitions", g_strdup(fields[2]), g_free);
            g_object_set_data_full(G_OBJECT(row), "detail", g_strdup(desc[3]), g_free);
        }
    }
    gtk_label_set_text(GTK_LABEL(p->blocked), blocked->str);
    gtk_label_set_text(GTK_LABEL(app->storage), count ? "Select a drive to plan changes." : "No eligible drives.");
    gtk_widget_set_sensitive(app->disk.button, count > 0);
    if (app->step == STORAGE && !app->exit_prompt)
        gtk_widget_grab_focus(count ? app->disk.button : app->rescan);
}

static void request(Installer *app, const char *command) {
    g_autoptr(GSubprocess) proc = launch(app, command, picker_value(&app->disk), app->plan.spec);
    if (!proc) {
        gtk_label_set_text(GTK_LABEL(app->storage), "Cannot start storage planner.");
        return;
    }
    app->scanning = TRUE;
    gtk_widget_set_sensitive(app->disk.button, FALSE);
    gtk_widget_set_sensitive(app->plan.options, FALSE);
    gtk_widget_set_sensitive(app->rescan, FALSE);
    gtk_label_set_text(GTK_LABEL(app->storage), "Checking storage…");
    g_subprocess_communicate_utf8_async(proc, NULL, NULL, completed, app);
}

void scan(Installer *app) {
    if (app->scanning) return;
    picker_clear(&app->disk);
    gtk_widget_hide(app->plan.options);
    g_clear_pointer(&app->plan.spec, g_free);
    request(app, app->live ? "--disks" : "--sample");
}

void storage_validate(Installer *app) {
    if (app->scanning) return;
    Storage *p = &app->plan;
    gboolean encrypted = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(p->encrypt));
    const char *key = gtk_entry_get_text(GTK_ENTRY(p->secret));
    if (encrypted && (g_utf8_strlen(key, -1) < 8 || !g_str_equal(key, gtk_entry_get_text(GTK_ENTRY(p->repeat))))) {
        gtk_label_set_text(GTK_LABEL(app->storage), "Enter matching disk passphrases of at least 8 characters.");
        gtk_widget_grab_focus(p->secret);
        return;
    }
    g_autoptr(GString) edits = g_string_new("");
    g_autoptr(GList) rows = gtk_container_get_children(GTK_CONTAINER(p->parts));
    for (GList *l = rows; p->mode == 2 && l; l = l->next) {
        const char *action = gtk_combo_box_get_active_id(g_object_get_data(l->data, "action"));
        const char *num = g_object_get_data(l->data, "number");
        if (!g_str_equal(action, "keep"))
            g_string_append_printf(edits, "%s%s=%s", edits->len ? "," : "", num, action);
    }
    gtk_spin_button_update(GTK_SPIN_BUTTON(p->amount));
    gtk_spin_button_update(GTK_SPIN_BUTTON(p->home));
    g_free(p->spec);
    p->spec = g_strdup_printf("%s:%s:%s:%s:%d:%d:%s", modes[p->mode],
        gtk_combo_box_get_active_id(GTK_COMBO_BOX(p->fs)), gtk_combo_box_get_active_id(GTK_COMBO_BOX(p->swap)),
        encrypted ? "luks" : "plain", p->mode ? gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(p->amount)) : 0,
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(p->home)), edits->str);
    request(app, "--plan");
}

void storage_review(Installer *app) {
    Storage *p = &app->plan;
    g_autofree char *drive = g_strdup_printf("%s · %s", gtk_label_get_text(GTK_LABEL(app->disk.label)),
        (char *)g_object_get_data(G_OBJECT(app->disk.selected), "detail"));
    gtk_label_set_text(GTK_LABEL(app->summary[3]), drive);
    gtk_label_set_text(GTK_LABEL(p->review), p->summary);
}
