#include "control.h"
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>

enum { OUTPUT, INPUT, PLAYBACK, RECORDING, GROUPS };
typedef struct {
    int group;
    guint32 index;
    pa_cvolume volume;
    gboolean muted, syncing;
    char *name;
    GtkWidget *box, *label, *scale, *level, *mute, *select;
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
    pa_cvolume_scale(&value, gtk_range_get_value(range) * PA_VOLUME_NORM / 100);
    switch (d->group) {
    case OUTPUT: finish(pa_context_set_sink_volume_by_index(context, d->index, &value, result, NULL)); break;
    case INPUT: finish(pa_context_set_source_volume_by_index(context, d->index, &value, result, NULL)); break;
    case PLAYBACK: finish(pa_context_set_sink_input_volume(context, d->index, &value, result, NULL)); break;
    case RECORDING: finish(pa_context_set_source_output_volume(context, d->index, &value, result, NULL)); break;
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

static void update(int group, guint32 index, const char *name, const char *description,
                   const pa_cvolume *value, int muted) {
    Device *d = find_device(group, index);
    if (!d) {
        d = g_new0(Device, 1);
        d->group = group;
        d->index = index;
        d->name = g_strdup(name);
        d->box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
        g_object_set_data_full(G_OBJECT(d->box), "device", d, release);
        gtk_container_add(GTK_CONTAINER(devices[group]), d->box);
        GtkWidget *header = row(d->box);
        d->label = caption(header, description);
        if (group < PLAYBACK) d->select = button(header, "Use", G_CALLBACK(select_device), d);
        GtkWidget *line = row(d->box);
        d->scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
        gtk_scale_set_draw_value(GTK_SCALE(d->scale), FALSE);
        gtk_box_pack_start(GTK_BOX(line), d->scale, TRUE, TRUE, 0);
        g_signal_connect(d->scale, "value-changed", G_CALLBACK(volume), d);
        d->level = fuji_label(line, "", "muted");
        gtk_label_set_width_chars(GTK_LABEL(d->level), 5);
        d->mute = button(line, "Mute", G_CALLBACK(mute), d);
        gtk_widget_show_all(d->box);
    }
    if (d->select) {
        gboolean active = g_strcmp0(defaults[group], name) == 0;
        gtk_button_set_label(GTK_BUTTON(d->select), active ? "Default" : "Use");
        gtk_widget_set_sensitive(d->select, !active);
    }
    gtk_label_set_text(GTK_LABEL(d->label), description);
    d->volume = *value;
    d->muted = muted;
    gtk_button_set_label(GTK_BUTTON(d->mute), muted ? "Unmute" : "Mute");
    double percent = 100. * pa_cvolume_max(value) / PA_VOLUME_NORM;
    g_autofree char *text = g_strdup_printf("%.0f%%", percent);
    gtk_label_set_text(GTK_LABEL(d->level), text);
    d->syncing = TRUE;
    gtk_range_set_value(GTK_RANGE(d->scale), percent);
    d->syncing = FALSE;
}

static void sink(pa_context *c G_GNUC_UNUSED, const pa_sink_info *i, int end, void *data G_GNUC_UNUSED) {
    if (!end && window) update(0, i->index, i->name, i->description, &i->volume, i->mute);
}

static void source(pa_context *c G_GNUC_UNUSED, const pa_source_info *i, int end, void *data G_GNUC_UNUSED) {
    if (!end && window && i->monitor_of_sink == PA_INVALID_INDEX)
        update(1, i->index, i->name, i->description, &i->volume, i->mute);
}

static void playback(pa_context *c G_GNUC_UNUSED, const pa_sink_input_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window || !i->has_volume) return;
    const char *app = pa_proplist_gets(i->proplist, PA_PROP_APPLICATION_NAME);
    update(PLAYBACK, i->index, NULL, app ? app : i->name, &i->volume, i->mute);
    gtk_widget_set_sensitive(find_device(PLAYBACK, i->index)->scale, i->volume_writable);
}

static void recording(pa_context *c G_GNUC_UNUSED, const pa_source_output_info *i, int end, void *data G_GNUC_UNUSED) {
    if (end || !window || !i->has_volume) return;
    const char *app = pa_proplist_gets(i->proplist, PA_PROP_APPLICATION_NAME);
    update(RECORDING, i->index, NULL, app ? app : i->name, &i->volume, i->mute);
    gtk_widget_set_sensitive(find_device(RECORDING, i->index)->scale, i->volume_writable);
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
    case PA_SUBSCRIPTION_EVENT_SERVER: finish(pa_context_get_server_info(c, server, NULL)); return;
    default: return;
    }
    if ((type & PA_SUBSCRIPTION_EVENT_TYPE_MASK) == PA_SUBSCRIPTION_EVENT_REMOVE) {
        Device *d = find_device(group, index);
        if (d) gtk_widget_destroy(d->box);
    } else if (group == PLAYBACK) finish(pa_context_get_sink_input_info(c, index, playback, NULL));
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
                                    PA_SUBSCRIPTION_MASK_SOURCE_OUTPUT, result, NULL));
        finish(pa_context_get_server_info(c, server, NULL));
        finish(pa_context_get_sink_input_info_list(c, playback, NULL));
        finish(pa_context_get_source_output_info_list(c, recording, NULL));
    } else if (pa_context_get_state(c) == PA_CONTEXT_FAILED) status("Audio service unavailable");
}

static void build(GtkWidget *panel) {
    GtkWidget *list = device_list(panel);
    const char *names[] = {"Output", "Microphones", "Playback", "Recording"};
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
