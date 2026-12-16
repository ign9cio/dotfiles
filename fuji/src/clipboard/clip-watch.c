#include "clip.h"
#include "data-control.h"
#include <gdk/gdkwayland.h>
#include <glib-unix.h>
#include <fcntl.h>
#include <unistd.h>

/* Use GDK's existing Wayland event queue. Never read the primary selection. */
static struct ext_data_control_manager_v1 *manager;
static void (*receive)(const char *, GBytes *);
static guint reading;
static const char *formats[] = {
    "text/uri-list", "image/png", "image/jpeg", "text/plain;charset=utf-8", "UTF8_STRING", "text/plain"
};

typedef struct {
    char *mime;
    int priority, fd;
    gboolean sensitive;
    GByteArray *bytes;
} Offer;

static void free_offer(gpointer data) {
    Offer *o = data;
    if (o->fd >= 0) close(o->fd);
    g_clear_pointer(&o->bytes, g_byte_array_unref);
    g_free(o->mime);
    g_free(o);
}

static gboolean read_offer(int fd, GIOCondition condition, gpointer data) {
    Offer *o = data;
    guint8 buf[65536];
    ssize_t n = read(fd, buf, sizeof(buf));
    if (n < 0 && (errno == EINTR || errno == EAGAIN) && !(condition & G_IO_ERR)) return G_SOURCE_CONTINUE;
    guint limit = g_str_has_prefix(o->mime, "image/") ? 16 * 1024 * 1024 : 1024 * 1024;
    if (n > 0 && o->bytes->len + n <= limit) {
        g_byte_array_append(o->bytes, buf, n);
        return G_SOURCE_CONTINUE;
    }
    reading = 0;
    if (n == 0 && o->bytes->len) {
        g_autoptr(GBytes) bytes = g_byte_array_free_to_bytes(g_steal_pointer(&o->bytes));
        receive(formats[o->priority], bytes);
    }
    return G_SOURCE_REMOVE;
}

static void mime_type(void *data, struct ext_data_control_offer_v1 *proxy G_GNUC_UNUSED, const char *mime) {
    Offer *o = data;
    if (g_str_equal(mime, "x-kde-passwordManagerHint") || g_str_equal(mime, "application/x-kde-passwordmanagerhint") ||
        g_str_equal(mime, "application/x-keepassxc") || g_str_equal(mime, "application/x-qt-image-sensitive"))
        o->sensitive = TRUE;
    for (int i = 0; i < o->priority; i++)
        if (!g_ascii_strcasecmp(mime, formats[i])) {
            o->priority = i;
            g_free(o->mime);
            o->mime = g_strdup(mime);
        }
}

static void offered(void *data G_GNUC_UNUSED, struct ext_data_control_device_v1 *device G_GNUC_UNUSED,
                    struct ext_data_control_offer_v1 *proxy) {
    static const struct ext_data_control_offer_v1_listener listener = {.offer = mime_type};
    Offer *o = g_new0(Offer, 1);
    o->fd = -1;
    o->priority = G_N_ELEMENTS(formats);
    ext_data_control_offer_v1_add_listener(proxy, &listener, o);
}

static void primary(void *data G_GNUC_UNUSED, struct ext_data_control_device_v1 *device G_GNUC_UNUSED,
                    struct ext_data_control_offer_v1 *proxy) {
    if (!proxy) return;
    free_offer(ext_data_control_offer_v1_get_user_data(proxy));
    ext_data_control_offer_v1_destroy(proxy);
}

static void selection(void *data, struct ext_data_control_device_v1 *device,
                      struct ext_data_control_offer_v1 *proxy) {
    g_clear_handle_id(&reading, g_source_remove);
    if (!proxy) return;
    Offer *o = ext_data_control_offer_v1_get_user_data(proxy);
    int fds[2];
    if (o->sensitive || !o->mime || !g_unix_open_pipe(fds, FD_CLOEXEC, NULL)) {
        primary(data, device, proxy);
        return;
    }
    o->fd = fds[0];
    g_unix_set_fd_nonblocking(o->fd, TRUE, NULL);
    o->bytes = g_byte_array_new();
    ext_data_control_offer_v1_receive(proxy, o->mime, fds[1]);
    close(fds[1]);
    ext_data_control_offer_v1_destroy(proxy);
    reading = g_unix_fd_add_full(G_PRIORITY_DEFAULT, o->fd, G_IO_IN | G_IO_HUP | G_IO_ERR,
                                 read_offer, o, free_offer);
}

static void finished(void *data G_GNUC_UNUSED, struct ext_data_control_device_v1 *device) {
    ext_data_control_device_v1_destroy(device);
    g_error("Clipboard seat disconnected");
}

static void global(void *data G_GNUC_UNUSED, struct wl_registry *registry, uint32_t name,
                   const char *interface, uint32_t version G_GNUC_UNUSED) {
    if (!manager && g_str_equal(interface, ext_data_control_manager_v1_interface.name))
        manager = wl_registry_bind(registry, name, &ext_data_control_manager_v1_interface, 1);
}

void clip_watch(void (*received)(const char *, GBytes *)) {
    static const struct wl_registry_listener globals = {.global = global};
    static const struct ext_data_control_device_v1_listener events = {
        .data_offer = offered, .selection = selection, .primary_selection = primary, .finished = finished
    };
    receive = received;
    GdkDisplay *display = gdk_display_get_default();
    struct wl_display *wl = gdk_wayland_display_get_wl_display(display);
    struct wl_registry *registry = wl_display_get_registry(wl);
    wl_registry_add_listener(registry, &globals, NULL);
    wl_display_roundtrip(wl);
    wl_registry_destroy(registry);
    if (!manager) g_error("The compositor does not support ext-data-control-v1");
    struct wl_seat *seat = gdk_wayland_seat_get_wl_seat(gdk_display_get_default_seat(display));
    struct ext_data_control_device_v1 *device = ext_data_control_manager_v1_get_data_device(manager, seat);
    ext_data_control_device_v1_add_listener(device, &events, NULL);
}
