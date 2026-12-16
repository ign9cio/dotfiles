#include "settings.h"
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>
#include <wp/wp.h>
#include <math.h>

#define FOLLOW "@system-default"
enum { OUTPUT, INPUT, PLAYBACK, RECORDING, CARD, GROUPS };
typedef struct {
    int group;
    guint32 index, node;
    pa_cvolume volume;
    gboolean muted, syncing, monitor;
    char *name, *port, *requested, *serial;
    guint32 target;
    GtkWidget *box, *label, *scale, *level, *mute, *select;
    GtkWidget *choice, *selector, *icon;
} Device;

static GtkWidget *devices[GROUPS];
static pa_context *context;
static char *defaults[2];
static Device masters[2];
static GtkWidget *pages, *tabs[4], *empty[4], *reset;
static WpMetadata *metadata;
static void refresh(void);

static void finish(pa_operation *op) {
    if (op) pa_operation_unref(op);
    else page_status(AUDIO_PAGE, pa_strerror(pa_context_errno(context)));
}

static void result(pa_context *c, int ok, void *data G_GNUC_UNUSED) {
    page_status(AUDIO_PAGE, ok ? "" : pa_strerror(pa_context_errno(c)));
    if (!ok && window) refresh();
}

static void volume(GtkRange *range, Device *d) {
    if (d->syncing || d->index == PA_INVALID_INDEX) return;
    pa_cvolume value = d->volume;
    pa_volume_t level = lround(gtk_range_get_value(range) * PA_VOLUME_NORM / 100);
    pa_cvolume_scale(&value, level);
    d->volume = value;
    switch (d->group) {
    case OUTPUT: finish(pa_context_set_sink_volume_by_index(context, d->index, &value, result, NULL)); break;
    case INPUT: finish(pa_context_set_source_volume_by_index(context, d->index, &value, result, NULL)); break;
    case PLAYBACK: finish(pa_context_set_sink_input_volume(context, d->index, &value, result, NULL)); break;
    case RECORDING: finish(pa_context_set_source_output_volume(context, d->index, &value, result, NULL)); break;
    }
}

/* A Pulse move to the already-connected device is a no-op. Set the policy
 * explicitly even then. -1 clears WirePlumber's saved target for the stream. */
static void set_route(Device *stream, Device *destination) {
    if (!metadata || stream->node == PA_INVALID_INDEX) {
        page_status(AUDIO_PAGE, "WirePlumber routing is unavailable");
        refresh();
        return;
    }
    g_autofree char *node = destination ? g_strdup_printf("%u", destination->node) : NULL;
    wp_metadata_set(metadata, stream->node, "target.node", "Spa:Id", node ? node : "-1");
    wp_metadata_set(metadata, stream->node, "target.object", "Spa:Id", destination ? destination->serial : "-1");
}

static void reset_routes(void) {
    for (int group = PLAYBACK; group <= RECORDING; group++) {
        g_autoptr(GList) rows = gtk_container_get_children(GTK_CONTAINER(devices[group]));
        for (GList *it = rows; it; it = it->next) {
            Device *d = g_object_get_data(it->data, "device");
            if (g_strcmp0(gtk_combo_box_get_active_id(GTK_COMBO_BOX(d->choice)), FOLLOW)) set_route(d, NULL);
        }
    }
}

static void choose(GtkComboBox *combo, Device *d) {
    const char *id = gtk_combo_box_get_active_id(combo);
    if (d->syncing || !id) return;
    if (d == &masters[OUTPUT] || d == &masters[INPUT]) {
        finish(d->group == OUTPUT ? pa_context_set_default_sink(context, id, result, NULL)
                                  : pa_context_set_default_source(context, id, result, NULL));
        return;
    }
    if (g_str_equal(id, FOLLOW)) {
        set_route(d, NULL);
        return;
    }
    if (d->group == PLAYBACK || d->group == RECORDING) {
        int group = d->group == PLAYBACK ? OUTPUT : INPUT;
        g_autoptr(GList) rows = gtk_container_get_children(GTK_CONTAINER(devices[group]));
        for (GList *it = rows; it; it = it->next) {
            Device *destination = g_object_get_data(it->data, "device");
            if (g_str_equal(destination->name, id) && destination->serial &&
                destination->node != PA_INVALID_INDEX && metadata) {
                set_route(d, destination);
                return;
            }
        }
    }
    switch (d->group) {
    case OUTPUT: finish(pa_context_set_sink_port_by_index(context, d->index, id, result, NULL)); break;
    case INPUT: finish(pa_context_set_source_port_by_index(context, d->index, id, result, NULL)); break;
    case CARD: finish(pa_context_set_card_profile_by_index(context, d->index, id, result, NULL)); break;
    case PLAYBACK: finish(pa_context_move_sink_input_by_name(context, d->index, id, result, NULL)); break;
    case RECORDING: finish(pa_context_move_source_output_by_name(context, d->index, id, result, NULL)); break;
    }
}

static void mute(GtkButton *b G_GNUC_UNUSED, Device *d) {
    switch (d->group) {
    case OUTPUT: finish(pa_context_set_sink_mute_by_index(context, d->index, !d->muted, result, NULL)); break;
    case INPUT: finish(pa_context_set_source_mute_by_index(context, d->index, !d->muted, result, NULL)); break;
    case PLAYBACK: finish(pa_context_set_sink_input_mute(context, d->index, !d->muted, result, NULL)); break;
    case RECORDING: finish(pa_context_set_source_output_mute(context, d->index, !d->muted, result, NULL)); break;
    }
}

static void select_device(GtkButton *b G_GNUC_UNUSED, Device *d) {
    finish(d->group == INPUT ? pa_context_set_default_source(context, d->name, result, NULL)
                    : pa_context_set_default_sink(context, d->name, result, NULL));
}

static Device *find_device(int group, guint32 index) {
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(devices[group]));
    for (GList *it = children; it; it = it->next) {
        Device *d = g_object_get_data(it->data, "device");
        if (d->index == index) return d;
    }
    return NULL;
}

static void release(gpointer data) {
    Device *d = data;
    g_free(d->port);
    g_free(d->requested);
    g_free(d->serial);
    g_free(d->name);
    g_free(d);
}

static gboolean scroll_past_volume(GtkWidget *scale, GdkEventScroll *event G_GNUC_UNUSED,
                                   gpointer data G_GNUC_UNUSED) {
    /* Skip GtkRange's volume adjustment but let the surrounding list scroll. */
    g_signal_stop_emission_by_name(scale, "scroll-event");
    return GDK_EVENT_PROPAGATE;
}

static GtkWidget *slider(GtkWidget *line, Device *d) {
    GtkWidget *scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 153, 1);
    gtk_scale_set_draw_value(GTK_SCALE(scale), FALSE);
    gtk_scale_add_mark(GTK_SCALE(scale), 100, GTK_POS_BOTTOM, NULL);
    gtk_box_pack_start(GTK_BOX(line), scale, TRUE, TRUE, 0);
    g_signal_connect(scale, "scroll-event", G_CALLBACK(scroll_past_volume), NULL);
    g_signal_connect(scale, "value-changed", G_CALLBACK(volume), d);
    return scale;
}

static GtkWidget *combo(Device *d, int width) {
    GtkWidget *widget = gtk_combo_box_text_new();
    g_autoptr(GList) cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(widget));
    g_object_set(cells->data, "ellipsize", PANGO_ELLIPSIZE_END, "width-chars", width,
                 "max-width-chars", width, NULL);
    g_signal_connect(widget, "changed", G_CALLBACK(choose), d);
    return widget;
}

static void style(GtkWidget *widget, const char *name) {
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), name);
}

static void set_level(GtkWidget *scale, GtkWidget *label, pa_volume_t value) {
    double percent = 100. * value / PA_VOLUME_NORM;
    g_autofree char *text = g_strdup_printf("%.0f%%", percent);
    gtk_label_set_text(GTK_LABEL(label), text);
    gtk_range_set_value(GTK_RANGE(scale), percent);
}

static Device *create(int group, guint32 index, const char *name) {
    Device *d = g_new0(Device, 1);
    d->group = group;
    d->index = index;
    d->name = g_strdup(name);
    d->target = PA_INVALID_INDEX;
    d->box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    g_object_set_data_full(G_OBJECT(d->box), "device", d, release);
    gtk_container_add(GTK_CONTAINER(devices[group]), d->box);
    style(d->box, "mixer-row");
    GtkWidget *line = row(d->box);
    if (group == PLAYBACK || group == RECORDING) {
        d->icon = fuji_label(line, group == PLAYBACK ? "󰐊" : "󰍬", "glyph");
        d->label = caption(line, "");
        gtk_label_set_max_width_chars(GTK_LABEL(d->label), 12);
        gtk_widget_set_size_request(d->label, 120, -1);
        gtk_widget_set_hexpand(d->label, FALSE);
        d->selector = d->choice = combo(d, 14);
        gtk_widget_set_size_request(d->choice, 180, -1);
        gtk_widget_set_valign(d->choice, GTK_ALIGN_CENTER);
        gtk_container_add(GTK_CONTAINER(line), d->choice);
    } else if (group < PLAYBACK) {
        style(d->box, "device-row");
        fuji_label(line, group == INPUT ? "󰍬  Input" : "󰕾  Output", "device-type");
        d->label = caption(line, "");
        d->select = button(line, "Use", G_CALLBACK(select_device), d);
        gtk_widget_set_size_request(d->select, 78, -1);
        style(d->select, "device-default");
        line = row(d->box);
        d->selector = d->choice = combo(d, 20);
        gtk_widget_set_size_request(d->choice, 240, -1);
        gtk_widget_set_tooltip_text(d->choice, "Device port");
        gtk_container_add(GTK_CONTAINER(line), d->choice);
    } else {
        d->label = caption(line, "");
        d->selector = row(d->box);
        fuji_label(d->selector, "Profile", "muted");
        d->choice = combo(d, 22);
        gtk_box_pack_start(GTK_BOX(d->selector), d->choice, TRUE, TRUE, 0);
    }
    style(d->label, "mixer-name");
    if (group != CARD) {
        d->scale = slider(line, d);
        d->level = fuji_label(line, "", "muted");
        gtk_label_set_width_chars(GTK_LABEL(d->level), 5);
        d->mute = button(line, "Mute", G_CALLBACK(mute), d);
        gtk_widget_set_valign(d->mute, GTK_ALIGN_CENTER);
        gtk_widget_set_size_request(d->mute, 78, -1);
    }
    gtk_widget_show_all(d->box);
    return d;
}

static Device *update(int group, guint32 index, const char *name, const char *description,
                      const pa_cvolume *value, int muted, gboolean writable) {
    Device *d = find_device(group, index);
    if (!d) d = create(group, index, name);
    if (d->select) {
        gboolean active = g_strcmp0(defaults[group], name) == 0;
        gtk_button_set_label(GTK_BUTTON(d->select), active ? "Default" : "Use");
        gtk_widget_set_sensitive(d->select, !active);
    }
    gtk_label_set_text(GTK_LABEL(d->label), description);
    gtk_widget_set_tooltip_text(d->label, description);
    d->muted = muted;
    gtk_button_set_label(GTK_BUTTON(d->mute), muted ? "Unmute" : "Mute");
    gtk_widget_set_sensitive(d->scale, writable);
    if (!value) {
        gtk_label_set_text(GTK_LABEL(d->level), "—");
        return d;
    }
    d->syncing = TRUE;
    d->volume = *value;
    set_level(d->scale, d->level, pa_cvolume_max(value));
    d->syncing = FALSE;
    return d;
}

/* Keep the popup and keyboard focus intact on unrelated volume events. */
static void choices(Device *d, GVariantBuilder *builder, const char *active) {
    GVariant *old = g_object_get_data(G_OBJECT(d->choice), "options");
    g_autoptr(GVariant) options = g_variant_ref_sink(g_variant_builder_end(builder));
    d->syncing = TRUE;
    if (!old || !g_variant_equal(old, options)) {
        gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(d->choice));
        GVariantIter iter;
        const char *key, *label;
        g_variant_iter_init(&iter, options);
        while (g_variant_iter_next(&iter, "(&s&s)", &key, &label))
            gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(d->choice), key, label);
        g_object_set_data_full(G_OBJECT(d->choice), "options", g_variant_ref(options),
                               (GDestroyNotify)g_variant_unref);
        gtk_widget_set_visible(d->selector, g_variant_n_children(options) > 0);
    }
    GtkComboBox *combo = GTK_COMBO_BOX(d->choice);
    if (g_strcmp0(gtk_combo_box_get_active_id(combo), active) &&
        (!active || !gtk_combo_box_set_active_id(combo, active)))
        gtk_combo_box_set_active(combo, -1);
    d->syncing = FALSE;
}

static void option(GVariantBuilder *options, const char *name, const char *label, gboolean missing) {
    g_autofree char *text = missing ? g_strdup_printf("%s (unavailable)", label) : NULL;
    g_variant_builder_add(options, "(ss)", name, text ? text : label);
}

static void device_option(GVariantBuilder *options, Device *d, GList *rows) {
    const char *description = gtk_label_get_text(GTK_LABEL(d->label));
    const char *label = d->port ? d->port : description;
    for (GList *it = rows; it; it = it->next) {
        Device *other = g_object_get_data(it->data, "device");
        if (other == d) continue;
        const char *other_label = other->port ? other->port : gtk_label_get_text(GTK_LABEL(other->label));
        if (g_str_equal(label, other_label)) {
            g_autofree char *qualified = g_strdup_printf("%s  ·  %s", label,
                g_str_equal(description, gtk_label_get_text(GTK_LABEL(other->label))) ? d->name : description);
            option(options, d->name, qualified, FALSE);
            return;
        }
    }
    option(options, d->name, label, FALSE);
}

/* A stream may be explicitly pinned to the same device as the default.
 * Compare its routing policy, not just its current connection. */
static gboolean follows_default(Device *stream) {
    const char *target = NULL;
    if (metadata && stream->node != PA_INVALID_INDEX) {
        target = wp_metadata_find(metadata, stream->node, "target.object", NULL);
        if (!target) target = wp_metadata_find(metadata, stream->node, "target.node", NULL);
    }
    if (!target) target = stream->requested;
    return !target || g_str_equal(target, "-1");
}

static void route(Device *stream) {
    int group = stream->group == PLAYBACK ? OUTPUT : INPUT;
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(devices[group]));
    GVariantBuilder options = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE("a(ss)"));
    const char *active = follows_default(stream) ? FOLLOW : NULL;
    option(&options, FOLLOW, "System default", FALSE);
    for (GList *it = children; it; it = it->next) {
        Device *d = g_object_get_data(it->data, "device");
        device_option(&options, d, children);
        if (stream->target == d->index) {
            if (!active) active = d->name;
            gtk_widget_set_tooltip_text(stream->choice, gtk_label_get_text(GTK_LABEL(d->label)));
        }
    }
    choices(stream, &options, active);
}

static void master(int group) {
    Device *m = &masters[group];
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(devices[group]));
    GVariantBuilder options = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE("a(ss)"));
    Device *selected = NULL;
    gboolean available = FALSE;
    for (GList *it = children; it; it = it->next) {
        Device *d = g_object_get_data(it->data, "device");
        if (d->monitor) continue;
        available = TRUE;
        device_option(&options, d, children);
        if (g_strcmp0(defaults[group], d->name) == 0) selected = d;
    }
    choices(m, &options, defaults[group]);
    gtk_widget_set_sensitive(m->choice, available);
    gtk_widget_set_sensitive(m->mute, selected != NULL);
    gtk_widget_set_sensitive(m->scale, selected != NULL);
    m->index = selected ? selected->index : PA_INVALID_INDEX;
    gtk_widget_set_tooltip_text(m->choice, selected ? gtk_label_get_text(GTK_LABEL(selected->label)) : NULL);
    gtk_label_set_text(GTK_LABEL(m->label), selected ? "  Default" : "No default device");
    m->syncing = TRUE;
    if (selected) {
        m->volume = selected->volume;
        m->muted = selected->muted;
        set_level(m->scale, m->level, pa_cvolume_max(&m->volume));
        gtk_button_set_label(GTK_BUTTON(m->mute), m->muted ? "Unmute" : "Mute");
    } else {
        gtk_label_set_text(GTK_LABEL(m->level), "—");
        gtk_range_set_value(GTK_RANGE(m->scale), 0);
        gtk_button_set_label(GTK_BUTTON(m->mute), "Mute");
    }
    m->syncing = FALSE;
}

static void refresh(void) {
    if (!window) return;
    int counts[GROUPS] = {0};
    gboolean pinned = FALSE;
    for (int group = 0; group < GROUPS; group++) {
        g_autoptr(GList) rows = gtk_container_get_children(GTK_CONTAINER(devices[group]));
        for (GList *it = rows; it; it = it->next) {
            Device *d = g_object_get_data(it->data, "device");
            if (d->monitor) continue;
            counts[group]++;
            if (group == PLAYBACK || group == RECORDING) {
                route(d);
                if (!follows_default(d)) pinned = TRUE;
            }
        }
        if (group < PLAYBACK) master(group);
    }
    for (int i = 0; i < 2; i++) {
        g_autofree char *title = g_strdup_printf("%s  %d", i ? "Recording" : "Playback", counts[i+PLAYBACK]);
        gtk_button_set_label(GTK_BUTTON(tabs[i]), title);
        gtk_widget_set_visible(empty[i], !counts[i+PLAYBACK]);
    }
    gtk_widget_set_visible(empty[2], !counts[OUTPUT] && !counts[INPUT]);
    gtk_widget_set_visible(empty[3], !counts[CARD]);
    gtk_widget_set_sensitive(reset, pinned && metadata);
}

static guint queued;

static gboolean flush_updates(gpointer unused G_GNUC_UNUSED) {
    queued = 0;
    refresh();
    return G_SOURCE_REMOVE;
}

static void schedule_refresh(void) {
    if (!queued && window && gtk_widget_get_visible(window)) queued = g_idle_add(flush_updates, NULL);
}

static void metadata_changed(WpMetadata *m G_GNUC_UNUSED, guint32 subject G_GNUC_UNUSED,
                             const char *key, const char *type G_GNUC_UNUSED,
                             const char *value G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED) {
    if (!key || g_str_has_prefix(key, "target.")) schedule_refresh();
}

static void metadata_added(WpObjectManager *manager G_GNUC_UNUSED, WpMetadata *m, gpointer data G_GNUC_UNUSED) {
    metadata = m;
    g_signal_connect(m, "changed", G_CALLBACK(metadata_changed), NULL);
    schedule_refresh();
}

static void metadata_removed(WpObjectManager *manager G_GNUC_UNUSED, WpMetadata *m, gpointer data G_GNUC_UNUSED) {
    if (m == metadata) metadata = NULL;
    schedule_refresh();
}

static void watch_routes(void) {
    static gboolean watching;
    if (watching) return;
    watching = TRUE;
    wp_init(WP_INIT_PIPEWIRE | WP_INIT_SPA_TYPES);
    WpCore *core = wp_core_new(NULL, NULL, NULL);
    WpObjectManager *manager = wp_object_manager_new();
    wp_object_manager_add_interest(manager, WP_TYPE_METADATA,
        WP_CONSTRAINT_TYPE_PW_GLOBAL_PROPERTY, "metadata.name", "=s", "default", NULL);
    wp_object_manager_request_object_features(manager, WP_TYPE_METADATA, WP_OBJECT_FEATURES_ALL);
    g_signal_connect(manager, "object-added", G_CALLBACK(metadata_added), NULL);
    g_signal_connect(manager, "object-removed", G_CALLBACK(metadata_removed), NULL);
    wp_core_install_object_manager(core, manager);
    wp_core_connect(core);
}

static void node_info(Device *d, pa_proplist *props) {
    const char *id = pa_proplist_gets(props, "object.id");
    d->node = id ? (guint32)g_ascii_strtoull(id, NULL, 10) : PA_INVALID_INDEX;
    g_free(d->serial);
    d->serial = g_strdup(pa_proplist_gets(props, "object.serial"));
}

static void sink(pa_context *c G_GNUC_UNUSED, const pa_sink_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window || !gtk_widget_get_visible(window)) return;
    Device *d = update(OUTPUT, i->index, i->name, i->description, &i->volume, i->mute, TRUE);
    node_info(d, i->proplist);
    GVariantBuilder ports = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE("a(ss)"));
    for (guint n = 0; n < i->n_ports; n++) {
        pa_sink_port_info *p = i->ports[n];
        option(&ports, p->name, p->description, p->available == PA_PORT_AVAILABLE_NO);
    }
    choices(d, &ports, i->active_port ? i->active_port->name : NULL);
    g_free(d->port);
    d->port = g_strdup(i->active_port ? i->active_port->description : NULL);
    schedule_refresh();
}

static void source(pa_context *c G_GNUC_UNUSED, const pa_source_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window || !gtk_widget_get_visible(window)) return;
    Device *d = update(INPUT, i->index, i->name, i->description, &i->volume, i->mute, TRUE);
    node_info(d, i->proplist);
    /* Loopback sources are recording destinations, not microphones. */
    d->monitor = i->monitor_of_sink != PA_INVALID_INDEX;
    gtk_widget_set_visible(d->box, !d->monitor);
    GVariantBuilder ports = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE("a(ss)"));
    for (guint n = 0; n < i->n_ports; n++) {
        pa_source_port_info *p = i->ports[n];
        option(&ports, p->name, p->description, p->available == PA_PORT_AVAILABLE_NO);
    }
    choices(d, &ports, i->active_port ? i->active_port->name : NULL);
    g_free(d->port);
    d->port = g_strdup(!d->monitor && i->active_port ? i->active_port->description : NULL);
    schedule_refresh();
}

static void stream_info(Device *d, pa_proplist *props, guint32 target) {
    d->target = target;
    node_info(d, props);
    const char *requested = pa_proplist_gets(props, "target.object");
    if (!requested) requested = pa_proplist_gets(props, "node.target");
    g_free(d->requested);
    d->requested = g_strdup(requested);
    const char *icon = pa_proplist_gets(props, PA_PROP_APPLICATION_ICON_NAME);
    g_autofree char *fallback = NULL;
    if (!icon) {
        fallback = g_ascii_strdown(gtk_label_get_text(GTK_LABEL(d->label)), -1);
        icon = fallback;
    }
    if (*icon && GTK_IS_LABEL(d->icon) && !g_object_get_data(G_OBJECT(d->icon), "checked")) {
        g_object_set_data(G_OBJECT(d->icon), "checked", GINT_TO_POINTER(1));
        g_autoptr(GIcon) themed = g_themed_icon_new(icon);
        g_autoptr(GdkPixbuf) pixbuf = fuji_icon(themed, 24);
        if (pixbuf) {
            GtkWidget *line = gtk_widget_get_parent(d->icon);
            gtk_widget_destroy(d->icon);
            d->icon = gtk_image_new_from_pixbuf(pixbuf);
            gtk_container_add(GTK_CONTAINER(line), d->icon);
            gtk_box_reorder_child(GTK_BOX(line), d->icon, 0);
            gtk_widget_show(d->icon);
        }
    }
    schedule_refresh();
}

static const char *app_name(pa_proplist *props, const char *fallback) {
    const char *app = pa_proplist_gets(props, PA_PROP_APPLICATION_NAME);
    if (!app || !*app) app = pa_proplist_gets(props, PA_PROP_APPLICATION_PROCESS_BINARY);
    return app && *app ? app : fallback;
}

static void playback(pa_context *c G_GNUC_UNUSED, const pa_sink_input_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window || !gtk_widget_get_visible(window)) return;
    Device *d = update(PLAYBACK, i->index, NULL, app_name(i->proplist, "Playback"),
                       i->has_volume ? &i->volume : NULL, i->mute,
                       i->has_volume && i->volume_writable);
    stream_info(d, i->proplist, i->sink);
}

static void recording(pa_context *c G_GNUC_UNUSED, const pa_source_output_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window || !gtk_widget_get_visible(window)) return;
    Device *d = update(RECORDING, i->index, NULL, app_name(i->proplist, "Recording"),
                       i->has_volume ? &i->volume : NULL, i->mute,
                       i->has_volume && i->volume_writable);
    stream_info(d, i->proplist, i->source);
}

static void card(pa_context *c G_GNUC_UNUSED, const pa_card_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window || !gtk_widget_get_visible(window)) return;
    Device *d = find_device(CARD, i->index);
    if (!d) d = create(CARD, i->index, i->name);
    const char *name = pa_proplist_gets(i->proplist, PA_PROP_DEVICE_DESCRIPTION);
    gtk_label_set_text(GTK_LABEL(d->label), name ? name : i->name);
    GVariantBuilder profiles = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE("a(ss)"));
    for (guint n = 0; i->profiles2 && n < i->n_profiles; n++) {
        pa_card_profile_info2 *p = i->profiles2[n];
        option(&profiles, p->name, p->description, !p->available);
    }
    choices(d, &profiles, i->active_profile2 ? i->active_profile2->name : NULL);
    schedule_refresh();
}

static void server(pa_context *c, const pa_server_info *i, void *data G_GNUC_UNUSED) {
    if (!i || !window || !gtk_widget_get_visible(window)) return;
    g_free(defaults[0]);
    g_free(defaults[1]);
    defaults[0] = g_strdup(i->default_sink_name);
    defaults[1] = g_strdup(i->default_source_name);
    finish(pa_context_get_sink_info_list(c, sink, NULL));
    finish(pa_context_get_source_info_list(c, source, NULL));
}

static void changed(pa_context *c, pa_subscription_event_type_t type, guint32 index, void *data G_GNUC_UNUSED) {
    if (!window || !gtk_widget_get_visible(window)) return;
    int facility = type & PA_SUBSCRIPTION_EVENT_FACILITY_MASK;
    int group;
    switch (facility) {
    case PA_SUBSCRIPTION_EVENT_SINK: group = OUTPUT; break;
    case PA_SUBSCRIPTION_EVENT_SOURCE: group = INPUT; break;
    case PA_SUBSCRIPTION_EVENT_SINK_INPUT: group = PLAYBACK; break;
    case PA_SUBSCRIPTION_EVENT_SOURCE_OUTPUT: group = RECORDING; break;
    case PA_SUBSCRIPTION_EVENT_CARD: group = CARD; break;
    case PA_SUBSCRIPTION_EVENT_SERVER: finish(pa_context_get_server_info(c, server, NULL)); return;
    default: return;
    }
    if ((type & PA_SUBSCRIPTION_EVENT_TYPE_MASK) == PA_SUBSCRIPTION_EVENT_REMOVE) {
        Device *d = find_device(group, index);
        if (d) gtk_widget_destroy(d->box);
        schedule_refresh();
    } else if (group == CARD) finish(pa_context_get_card_info_by_index(c, index, card, NULL));
    else if (group == PLAYBACK) finish(pa_context_get_sink_input_info(c, index, playback, NULL));
    else if (group == RECORDING) finish(pa_context_get_source_output_info(c, index, recording, NULL));
    else if (group == INPUT) finish(pa_context_get_source_info_by_index(c, index, source, NULL));
    else finish(pa_context_get_sink_info_by_index(c, index, sink, NULL));
}

static void resume_audio(void) {
    pa_context *c = context;
    if (pa_context_get_state(c) == PA_CONTEXT_READY && gtk_widget_get_visible(window)) {
        page_status(AUDIO_PAGE, "");
        pa_context_set_subscribe_callback(c, changed, NULL);
        finish(pa_context_subscribe(c, PA_SUBSCRIPTION_MASK_SERVER | PA_SUBSCRIPTION_MASK_SINK |
                                    PA_SUBSCRIPTION_MASK_SOURCE | PA_SUBSCRIPTION_MASK_SINK_INPUT |
                                    PA_SUBSCRIPTION_MASK_SOURCE_OUTPUT | PA_SUBSCRIPTION_MASK_CARD, result, NULL));
        finish(pa_context_get_server_info(c, server, NULL));
        finish(pa_context_get_card_info_list(c, card, NULL));
        finish(pa_context_get_sink_input_info_list(c, playback, NULL));
        finish(pa_context_get_source_output_info_list(c, recording, NULL));
    } else if (pa_context_get_state(c) == PA_CONTEXT_FAILED) page_status(AUDIO_PAGE, "Audio service unavailable");
}

static void connected(pa_context *c G_GNUC_UNUSED, void *data G_GNUC_UNUSED) {
    resume_audio();
}

static void pause_audio(void) {
    if (pa_context_get_state(context) == PA_CONTEXT_READY)
        finish(pa_context_subscribe(context, PA_SUBSCRIPTION_MASK_NULL, NULL, NULL));
    g_clear_handle_id(&queued, g_source_remove);
    for (int group = 0; group < GROUPS; group++) empty_box(devices[group]);
}

static void overview(GtkWidget *cards, int group) {
    Device *m = &masters[group];
    m->group = group;
    m->index = PA_INVALID_INDEX;
    m->box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    style(m->box, "master");
    gtk_box_pack_start(GTK_BOX(cards), m->box, TRUE, TRUE, 0);
    GtkWidget *header = row(m->box);
    fuji_label(header, group == OUTPUT ? "󰕾" : "󰍬", "glyph");
    style(caption(header, group == OUTPUT ? "Output" : "Input"), "mixer-name");
    m->level = fuji_label(header, "—", "master-level");
    m->selector = m->choice = combo(m, 22);
    gtk_container_add(GTK_CONTAINER(m->box), m->choice);
    m->scale = slider(row(m->box), m);
    GtkWidget *bottom = row(m->box);
    m->label = caption(bottom, "");
    style(m->label, "master-default");
    m->mute = button(bottom, "Mute", G_CALLBACK(mute), m);
    gtk_widget_set_size_request(m->mute, 80, -1);
}

static void switch_page(GtkButton *button, gpointer data) {
    gtk_stack_set_visible_child(GTK_STACK(pages), data);
    for (int i = 0; i < 4; i++) {
        GtkStyleContext *css = gtk_widget_get_style_context(tabs[i]);
        if (tabs[i] == GTK_WIDGET(button)) gtk_style_context_add_class(css, "selected");
        else gtk_style_context_remove_class(css, "selected");
    }
}

static gboolean shortcut(GtkWidget *widget G_GNUC_UNUSED, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    if ((event->state & gtk_accelerator_get_default_mod_mask()) ||
        event->keyval < GDK_KEY_1 || event->keyval > GDK_KEY_4) return FALSE;
    GtkWidget *tab = tabs[event->keyval - GDK_KEY_1];
    gtk_button_clicked(GTK_BUTTON(tab));
    gtk_widget_grab_focus(tab);
    return TRUE;
}

static gboolean clear_focus(GtkWidget *widget, GdkEventButton *event, gpointer data G_GNUC_UNUSED) {
    if (event->button != GDK_BUTTON_PRIMARY) return GDK_EVENT_PROPAGATE;
    for (GtkWidget *target = gtk_get_event_widget((GdkEvent *)event);
         target && target != widget; target = gtk_widget_get_parent(target)) {
        if (GTK_IS_BUTTON(target) || GTK_IS_RANGE(target) || GTK_IS_COMBO_BOX(target))
            return GDK_EVENT_PROPAGATE;
    }
    gtk_window_set_focus(GTK_WINDOW(window), NULL);
    return GDK_EVENT_PROPAGATE;
}

void audio_page(GtkWidget *panel) {
    gtk_widget_set_name(panel, "mixer");
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(panel));
    GtkWidget *title = g_object_ref(children->data);
    gtk_container_remove(GTK_CONTAINER(panel), title);
    GtkWidget *header = row(panel);
    gtk_box_pack_start(GTK_BOX(header), title, TRUE, TRUE, 0);
    g_object_unref(title);
    reset = button(header, "Reset all routing", G_CALLBACK(reset_routes), NULL);
    gtk_widget_set_tooltip_text(reset, "Return all active playback and recording streams to System default");
    GtkWidget *cards = row(panel);
    gtk_box_set_spacing(GTK_BOX(cards), 16);
    gtk_box_set_homogeneous(GTK_BOX(cards), TRUE);
    overview(cards, OUTPUT);
    overview(cards, INPUT);
    for (int i = 0; i < 2; i++) {
        Device *m = &masters[i];
        gtk_range_set_adjustment(GTK_RANGE(overview_controls.slider[i]),
                                 gtk_range_get_adjustment(GTK_RANGE(m->scale)));
        g_object_bind_property(m->level, "label", overview_controls.level[i], "label", G_BINDING_SYNC_CREATE);
        g_object_bind_property(m->mute, "label", overview_controls.mute[i], "label", G_BINDING_SYNC_CREATE);
        g_object_bind_property(m->mute, "sensitive", overview_controls.mute[i], "sensitive", G_BINDING_SYNC_CREATE);
        g_object_bind_property(m->scale, "sensitive", overview_controls.slider[i], "sensitive", G_BINDING_SYNC_CREATE);
        g_signal_connect_swapped(overview_controls.mute[i], "clicked", G_CALLBACK(gtk_button_clicked), m->mute);
    }

    GtkWidget *bar = row(panel);
    style(bar, "mixer-tabs");
    pages = gtk_stack_new();
    gtk_box_pack_start(GTK_BOX(panel), pages, TRUE, TRUE, 0);
    const char *names[] = {"Playback", "Recording", "Devices", "Profiles"};
    const char *messages[] = {"No apps playing audio", "No apps recording audio",
                              "No audio devices", "No audio profiles"};
    for (int i = 0; i < GROUPS; i++) devices[i] = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    for (int i = 0; i < 4; i++) {
        GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
        gtk_widget_set_size_request(scroll, -1, 194);
        gtk_stack_add_named(GTK_STACK(pages), scroll, names[i]);
        GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        gtk_container_add(GTK_CONTAINER(scroll), list);
        empty[i] = fuji_label(list, messages[i], "muted");
        gtk_label_set_xalign(GTK_LABEL(empty[i]), .5);
        gtk_widget_set_vexpand(empty[i], TRUE);
        int group = i < 2 ? PLAYBACK+i : i == 2 ? OUTPUT : CARD;
        gtk_container_add(GTK_CONTAINER(list), devices[group]);
        if (i == 2) gtk_container_add(GTK_CONTAINER(list), devices[INPUT]);
        tabs[i] = button(bar, names[i], G_CALLBACK(switch_page), scroll);
    }
    gtk_widget_show_all(panel);
    gtk_button_clicked(GTK_BUTTON(tabs[0]));
    gtk_widget_add_events(panel, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(panel, "button-press-event", G_CALLBACK(clear_focus), NULL);
    g_signal_connect(panel, "key-press-event", G_CALLBACK(shortcut), NULL);
    refresh();
    g_signal_connect(panel, "map", G_CALLBACK(watch_routes), NULL);
    page_status(AUDIO_PAGE, "Connecting…");
    pa_glib_mainloop *loop = pa_glib_mainloop_new(NULL);
    context = pa_context_new(pa_glib_mainloop_get_api(loop), "Fuji Audio");
    g_signal_connect_after(window, "show", G_CALLBACK(resume_audio), NULL);
    g_signal_connect(window, "hide", G_CALLBACK(pause_audio), NULL);
    pa_context_set_state_callback(context, connected, NULL);
    if (pa_context_connect(context, NULL, PA_CONTEXT_NOAUTOSPAWN, NULL) < 0)
        page_status(AUDIO_PAGE, "Audio service unavailable");
}
