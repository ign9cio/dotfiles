#include "control.h"
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>
#include <math.h>

enum { OUTPUT, INPUT, PLAYBACK, RECORDING, CARD, GROUPS };
typedef struct {
    int group;
    guint32 index;
    pa_cvolume volume;
    gboolean muted, syncing;
    char *name;
    guint32 target;
    GtkWidget *box, *label, *scale, *level, *mute, *select;
    GtkWidget *choice, *selector;
} Device;

static GtkWidget *devices[GROUPS];
static pa_context *context;
static char *defaults[2];

static void finish(pa_operation *op) {
    if (op) pa_operation_unref(op);
    else status(pa_strerror(pa_context_errno(context)));
}

static void result(pa_context *c, int ok, void *data G_GNUC_UNUSED) {
    status(ok ? "" : pa_strerror(pa_context_errno(c)));
}

static void volume(GtkRange *range, Device *d) {
    if (d->syncing) return;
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

static void choose(GtkComboBox *combo, Device *d) {
    const char *id = gtk_combo_box_get_active_id(combo);
    if (d->syncing || !id) return;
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
    g_free(d->name);
    g_free(d);
}

static GtkWidget *slider(GtkWidget *line, Device *d) {
    GtkWidget *scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 153, 1);
    gtk_scale_set_draw_value(GTK_SCALE(scale), FALSE);
    gtk_scale_add_mark(GTK_SCALE(scale), 100, GTK_POS_BOTTOM, NULL);
    gtk_box_pack_start(GTK_BOX(line), scale, TRUE, TRUE, 0);
    g_signal_connect(scale, "value-changed", G_CALLBACK(volume), d);
    return scale;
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
    GtkWidget *header = row(d->box);
    d->label = caption(header, "");
    if (group < PLAYBACK) d->select = button(header, "Use", G_CALLBACK(select_device), d);
    d->selector = row(d->box);
    const char *labels[] = {"Port", "Port", "Play on", "Record from", "Profile"};
    fuji_label(d->selector, labels[group], "muted");
    d->choice = gtk_combo_box_text_new();
    gtk_box_pack_start(GTK_BOX(d->selector), d->choice, TRUE, TRUE, 0);
    g_autoptr(GList) cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(d->choice));
    g_object_set(cells->data, "ellipsize", PANGO_ELLIPSIZE_END, "width-chars", 20, NULL);
    g_signal_connect(d->choice, "changed", G_CALLBACK(choose), d);
    if (group != CARD) {
        GtkWidget *line = row(d->box);
        d->scale = slider(line, d);
        d->level = fuji_label(line, "", "muted");
        gtk_label_set_width_chars(GTK_LABEL(d->level), 5);
        d->mute = button(line, "Mute", G_CALLBACK(mute), d);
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
    if (!active || !gtk_combo_box_set_active_id(GTK_COMBO_BOX(d->choice), active))
        gtk_combo_box_set_active(GTK_COMBO_BOX(d->choice), -1);
    d->syncing = FALSE;
}

static void option(GVariantBuilder *options, const char *name, const char *label, gboolean missing) {
    g_autofree char *text = missing ? g_strdup_printf("%s (unavailable)", label) : NULL;
    g_variant_builder_add(options, "(ss)", name, text ? text : label);
}

static void route(Device *stream) {
    int group = stream->group == PLAYBACK ? OUTPUT : INPUT;
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(devices[group]));
    GVariantBuilder options = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE("a(ss)"));
    const char *active = NULL;
    for (GList *it = children; it; it = it->next) {
        Device *d = g_object_get_data(it->data, "device");
        option(&options, d->name, gtk_label_get_text(GTK_LABEL(d->label)), FALSE);
        if (stream->target == d->index) active = d->name;
    }
    choices(stream, &options, active);
}

static void routes(int group) {
    g_autoptr(GList) children = gtk_container_get_children(GTK_CONTAINER(devices[group + PLAYBACK]));
    for (GList *it = children; it; it = it->next) route(g_object_get_data(it->data, "device"));
}

static void sink(pa_context *c G_GNUC_UNUSED, const pa_sink_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window) return;
    Device *d = update(OUTPUT, i->index, i->name, i->description, &i->volume, i->mute, TRUE);
    GVariantBuilder ports = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE("a(ss)"));
    for (guint n = 0; n < i->n_ports; n++) {
        pa_sink_port_info *p = i->ports[n];
        option(&ports, p->name, p->description, p->available == PA_PORT_AVAILABLE_NO);
    }
    choices(d, &ports, i->active_port ? i->active_port->name : NULL);
    routes(OUTPUT);
}

static void source(pa_context *c G_GNUC_UNUSED, const pa_source_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window) return;
    Device *d = update(INPUT, i->index, i->name, i->description, &i->volume, i->mute, TRUE);
    /* Loopback sources are recording destinations, not microphones. */
    gtk_widget_set_visible(d->box, i->monitor_of_sink == PA_INVALID_INDEX);
    GVariantBuilder ports = G_VARIANT_BUILDER_INIT(G_VARIANT_TYPE("a(ss)"));
    for (guint n = 0; n < i->n_ports; n++) {
        pa_source_port_info *p = i->ports[n];
        option(&ports, p->name, p->description, p->available == PA_PORT_AVAILABLE_NO);
    }
    choices(d, &ports, i->active_port ? i->active_port->name : NULL);
    routes(INPUT);
}

static void playback(pa_context *c G_GNUC_UNUSED, const pa_sink_input_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window) return;
    const char *app = pa_proplist_gets(i->proplist, PA_PROP_APPLICATION_NAME);
    g_autofree char *title = app ? g_strdup_printf("%s  ·  %s", app, i->name) : g_strdup(i->name);
    Device *d = update(PLAYBACK, i->index, NULL, title, i->has_volume ? &i->volume : NULL, i->mute,
                       i->has_volume && i->volume_writable);
    d->target = i->sink;
    route(d);
}

static void recording(pa_context *c G_GNUC_UNUSED, const pa_source_output_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window) return;
    const char *app = pa_proplist_gets(i->proplist, PA_PROP_APPLICATION_NAME);
    g_autofree char *title = app ? g_strdup_printf("%s  ·  %s", app, i->name) : g_strdup(i->name);
    Device *d = update(RECORDING, i->index, NULL, title, i->has_volume ? &i->volume : NULL, i->mute,
                       i->has_volume && i->volume_writable);
    d->target = i->source;
    route(d);
}

static void card(pa_context *c G_GNUC_UNUSED, const pa_card_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window) return;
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
}

static void server(pa_context *c, const pa_server_info *i, void *data G_GNUC_UNUSED) {
    if (!i) return;
    g_free(defaults[0]);
    g_free(defaults[1]);
    defaults[0] = g_strdup(i->default_sink_name);
    defaults[1] = g_strdup(i->default_source_name);
    finish(pa_context_get_sink_info_list(c, sink, NULL));
    finish(pa_context_get_source_info_list(c, source, NULL));
}

static void changed(pa_context *c, pa_subscription_event_type_t type, guint32 index, void *data G_GNUC_UNUSED) {
    if (!window) return;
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
        if (group < PLAYBACK) routes(group);
    } else if (group == CARD) finish(pa_context_get_card_info_by_index(c, index, card, NULL));
    else if (group == PLAYBACK) finish(pa_context_get_sink_input_info(c, index, playback, NULL));
    else if (group == RECORDING) finish(pa_context_get_source_output_info(c, index, recording, NULL));
    else if (group == INPUT) finish(pa_context_get_source_info_by_index(c, index, source, NULL));
    else finish(pa_context_get_sink_info_by_index(c, index, sink, NULL));
}

static void connected(pa_context *c, void *data G_GNUC_UNUSED) {
    if (pa_context_get_state(c) == PA_CONTEXT_READY) {
        status("");
        pa_context_set_subscribe_callback(c, changed, NULL);
        finish(pa_context_subscribe(c, PA_SUBSCRIPTION_MASK_SERVER | PA_SUBSCRIPTION_MASK_SINK |
                                    PA_SUBSCRIPTION_MASK_SOURCE | PA_SUBSCRIPTION_MASK_SINK_INPUT |
                                    PA_SUBSCRIPTION_MASK_SOURCE_OUTPUT | PA_SUBSCRIPTION_MASK_CARD, result, NULL));
        finish(pa_context_get_server_info(c, server, NULL));
        finish(pa_context_get_card_info_list(c, card, NULL));
        finish(pa_context_get_sink_input_info_list(c, playback, NULL));
        finish(pa_context_get_source_output_info_list(c, recording, NULL));
    } else if (pa_context_get_state(c) == PA_CONTEXT_FAILED) status("Audio service unavailable");
}

static void build(GtkWidget *panel) {
    GtkWidget *list = device_list(panel);
    gtk_widget_set_name(list, "mixer");
    gtk_widget_set_size_request(gtk_widget_get_ancestor(list, GTK_TYPE_SCROLLED_WINDOW), -1, 460);
    const char *names[] = {"Output", "Microphones", "Playback", "Recording", "Configuration"};
    for (int i = 0; i < GROUPS; i++) {
        fuji_label(list, names[i], "muted");
        devices[i] = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
        gtk_container_add(GTK_CONTAINER(list), devices[i]);
    }
    status("Connecting…");
    pa_glib_mainloop *loop = pa_glib_mainloop_new(NULL);
    context = pa_context_new(pa_glib_mainloop_get_api(loop), "Fuji Audio");
    pa_context_set_state_callback(context, connected, NULL);
    if (pa_context_connect(context, NULL, PA_CONTEXT_NOAUTOSPAWN, NULL) < 0)
        status("Audio service unavailable");
}

int main(void) {
    return control("Audio", "Audio & microphone", build);
}
