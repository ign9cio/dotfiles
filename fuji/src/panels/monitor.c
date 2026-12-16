/* Fuji's performance window. Collect a sample only while the window is open. */
#include "ui.h"
#include <dlfcn.h>
#include <glob.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/sysinfo.h>

#define HISTORY 60
typedef unsigned long long Counter;

enum chart_type { UTILIZATION, CAPACITY };
typedef struct {
    GtkWidget *value, *chart, *detail, *box;
    double samples[HISTORY];
    unsigned count;
    enum chart_type type;
} Metric;

typedef struct {
    GtkWidget *value, *unit;
} Rate;

typedef struct {
    Counter total, idle, read, written, received, sent;
    gint64 time;
} Sample;

static GtkWidget *window, *uptime;
static Metric cpu, memory, gpu, storage;
static Rate download, upload, reads, writes;
static Sample previous;
static char *cpu_temp, *gpu_busy, *gpu_temp, *gpu_vram;
static GPtrArray *drives;
static double seconds;

/* Optional NVML ABI from nvidia-utils. No CUDA SDK or driver is needed to build. */
typedef struct { unsigned gpu, memory; } NvUtilization;
typedef struct { Counter total, free, used; } NvMemory;
typedef struct nvmlDevice_st *NvDevice;
typedef struct {
    void *library;
    NvDevice device;
    int (*shutdown)(void);
    int (*utilization)(NvDevice, NvUtilization *);
    int (*temperature)(NvDevice, unsigned, unsigned *);
    int (*memory)(NvDevice, NvMemory *);
} Nvidia;

static Nvidia nv;

static void close_nvidia(void) {
    if (!nv.library) return;
    if (nv.shutdown) nv.shutdown();
    dlclose(nv.library);
    nv = (Nvidia){0};
}

static void open_nvidia(void) {
    nv.library = dlopen("libnvidia-ml.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!nv.library) return;
    int (*init)(void) = dlsym(nv.library, "nvmlInit_v2");
    int (*shutdown_fn)(void) = dlsym(nv.library, "nvmlShutdown");
    int (*get_device)(unsigned, NvDevice *) = dlsym(nv.library, "nvmlDeviceGetHandleByIndex_v2");
    nv.utilization = dlsym(nv.library, "nvmlDeviceGetUtilizationRates");
    nv.temperature = dlsym(nv.library, "nvmlDeviceGetTemperature");
    nv.memory = dlsym(nv.library, "nvmlDeviceGetMemoryInfo");
    if (!init || !shutdown_fn || !get_device || !nv.utilization || init() != 0) {
        close_nvidia();
        return;
    }
    nv.shutdown = shutdown_fn;
    if (get_device(0, &nv.device) != 0) close_nvidia();
}

static void set_text(GtkWidget *widget, const char *format, ...) G_GNUC_PRINTF(2, 3);
static void set_text(GtkWidget *widget, const char *format, ...) {
    va_list args;
    va_start(args, format);
    g_autofree char *text = g_strdup_vprintf(format, args);
    va_end(args);
    gtk_label_set_text(GTK_LABEL(widget), text);
}

static gboolean plot(GtkWidget *widget, cairo_t *cr, Metric *metric) {
    double w = gtk_widget_get_allocated_width(widget);
    double h = gtk_widget_get_allocated_height(widget);
    GdkRGBA color;
    gtk_style_context_get_color(gtk_widget_get_style_context(widget), GTK_STATE_FLAG_NORMAL, &color);
    if (metric->type == CAPACITY) {
        /* Clip the fill rather than rounding small values up to a whole segment. */
        double step = (w + 3) / 44;
        for (int i = 0; i < 44; i++)
            cairo_rectangle(cr, round(i * step), 0, round((i + 1) * step) - round(i * step) - 3, h);
        cairo_clip(cr);
        cairo_set_source_rgb(cr, .22, .22, .22);
        cairo_paint(cr);
        gdk_cairo_set_source_rgba(cr, &color);
        cairo_rectangle(cr, 0, 0, w * metric->samples[0] / 100, h);
        cairo_fill(cr);
        return TRUE;
    }
    cairo_set_source_rgb(cr, .17, .17, .17);
    cairo_set_line_width(cr, 1);
    for (int i = 0; i <= 3; i++) {
        double y = floor((h - 1) * i / 3) + .5;
        cairo_move_to(cr, 0, y);
        cairo_line_to(cr, w, y);
    }
    cairo_stroke(cr);
    if (!metric->count) return TRUE;
    double step = (w - 6) / (HISTORY - 1);
    double left = w - 3 - step * (metric->count - 1);
    double y = 0;
    for (unsigned i = 0; i < metric->count; i++) {
        y = h - 4 - (h - 8) * metric->samples[i] / 100;
        cairo_line_to(cr, left + step * i, y);
    }
    gdk_cairo_set_source_rgba(cr, &color);
    cairo_set_line_width(cr, 1.6);
    cairo_stroke_preserve(cr);
    cairo_line_to(cr, w - 3, h);
    cairo_line_to(cr, left, h);
    cairo_pattern_t *fade = cairo_pattern_create_linear(0, 0, 0, h);
    cairo_pattern_add_color_stop_rgba(fade, 0, color.red, color.green, color.blue, .45);
    cairo_pattern_add_color_stop_rgba(fade, 1, color.red, color.green, color.blue, .04);
    cairo_set_source(cr, fade);
    cairo_fill(cr);
    cairo_pattern_destroy(fade);
    gdk_cairo_set_source_rgba(cr, &color);
    cairo_arc(cr, w - 3, y, 2.6, 0, 2 * G_PI);
    cairo_fill(cr);
    return TRUE;
}

static void align_right(GtkWidget *widget) {
    gtk_widget_set_hexpand(widget, TRUE);
    gtk_label_set_xalign(GTK_LABEL(widget), 1);
}

static void card(GtkWidget *row, Metric *metric, enum chart_type type, const char *name) {
    gboolean graph = type == UTILIZATION;
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    metric->box = box;
    metric->type = type;
    gtk_style_context_add_class(gtk_widget_get_style_context(box), graph ? "graph" : "capacity");
    gtk_container_add(GTK_CONTAINER(row), box);
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 32);
    gtk_container_add(GTK_CONTAINER(box), header);
    fuji_label(header, name, "heading");
    metric->detail = fuji_label(header, "—", "detail");
    metric->value = fuji_label(header, "—", "value");
    align_right(metric->value);
    metric->chart = gtk_drawing_area_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(metric->chart), "sparkline");
    gtk_widget_set_size_request(metric->chart, -1, graph ? 96 : 10);
    g_signal_connect(metric->chart, "draw", G_CALLBACK(plot), metric);
    gtk_box_pack_start(GTK_BOX(box), metric->chart, graph, TRUE, 0);
    if (graph) {
        GtkWidget *axis = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
        gtk_container_add(GTK_CONTAINER(box), axis);
        fuji_label(axis, "−60 s", "muted");
        align_right(fuji_label(axis, "Now", "muted"));
    }
}

static void rate_column(GtkWidget *row, Rate *rate, const char *title) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_add(GTK_CONTAINER(row), box);
    fuji_label(box, title, "muted");
    GtkWidget *reading = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(box), reading);
    rate->value = fuji_label(reading, "—", "rate");
    rate->unit = fuji_label(reading, "", "unit");
    gtk_widget_set_valign(rate->unit, GTK_ALIGN_BASELINE);
    gtk_widget_set_valign(rate->value, GTK_ALIGN_BASELINE);
}

static char *size_text(double bytes, const char **suffix) {
    static const char *units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    unsigned unit = 0;
    while (bytes >= 1024 && unit + 1 < G_N_ELEMENTS(units)) {
        bytes /= 1024;
        unit++;
    }
    *suffix = units[unit];
    return g_strdup_printf(bytes < 100 && unit ? "%.1f" : "%.0f", bytes);
}

static void push(Metric *metric, double value) {
    if (metric->type == CAPACITY) metric->count = 0;
    if (metric->count == HISTORY) {
        memmove(metric->samples, metric->samples + 1, (HISTORY - 1) * sizeof(double));
        metric->count--;
    }
    metric->samples[metric->count++] = value;
    set_text(metric->value, "%.0f%%", value);
    gtk_widget_queue_draw(metric->chart);
}

static char *contents(const char *path) {
    char *data = NULL;
    if (path) g_file_get_contents(path, &data, NULL, NULL);
    return data;
}

static char *temperature(const char *path) {
    g_autofree char *text = contents(path);
    return text ? g_strdup_printf("%.0f °C", g_ascii_strtod(text, NULL) / 1000) : g_strdup("—");
}

static void discover_devices(void) {
    glob_t files = {0};
    drives = g_ptr_array_new_with_free_func(g_free);
    glob("/sys/block/*/device", 0, NULL, &files);
    for (size_t i = 0; i < files.gl_pathc; i++) {
        g_autofree char *dir = g_path_get_dirname(files.gl_pathv[i]);
        g_ptr_array_add(drives, g_build_filename(dir, "stat", NULL));
    }
    globfree(&files);
    glob("/sys/class/hwmon/hwmon*/name", 0, NULL, &files);
    for (size_t i = 0; i < files.gl_pathc && !cpu_temp; i++) {
        g_autofree char *name = contents(files.gl_pathv[i]);
        if (!name) continue;
        g_strchomp(name);
        if (g_str_equal(name, "k10temp") || g_str_equal(name, "coretemp") ||
            g_str_equal(name, "cpu_thermal")) {
            g_autofree char *dir = g_path_get_dirname(files.gl_pathv[i]);
            cpu_temp = g_build_filename(dir, "temp1_input", NULL);
        }
    }
    globfree(&files);
    glob("/sys/class/drm/card*/device/gpu_busy_percent", 0, NULL, &files);
    if (files.gl_pathc) gpu_busy = g_strdup(files.gl_pathv[0]);
    globfree(&files);
    if (gpu_busy) {
        g_autofree char *dir = g_path_get_dirname(gpu_busy);
        gpu_vram = g_build_filename(dir, "mem_info_vram_used", NULL);
        g_autofree char *pattern = g_build_filename(dir, "hwmon/*/temp1_input", NULL);
        glob(pattern, 0, NULL, &files);
        if (files.gl_pathc) gpu_temp = g_strdup(files.gl_pathv[0]);
        globfree(&files);
    }
}

static Sample counters(void) {
    Sample sample = { .time = g_get_monotonic_time() };
    FILE *file = fopen("/proc/stat", "r");
    if (file) {
        Counter ticks[8] = {0};
        for (int i = 0; i < 8; i++) {
            if (fscanf(file, i == 0 ? "cpu %llu" : "%llu", &ticks[i]) != 1) break;
            sample.total += ticks[i];
        }
        sample.idle = ticks[3] + ticks[4];
        fclose(file);
    }
    for (unsigned i = 0; i < drives->len; i++) {
        g_autofree char *stat = contents(g_ptr_array_index(drives, i));
        Counter read, written;
        /* Block statistics express sectors in 512-byte units. */
        if (stat && sscanf(stat, "%*s %*s %llu %*s %*s %*s %llu", &read, &written) == 2) {
            sample.read += read * 512;
            sample.written += written * 512;
        }
    }
    file = fopen("/proc/net/dev", "r");
    if (file) {
        char line[512], name[64];
        Counter rx, tx;
        while (fgets(line, sizeof line, file)) {
            if (sscanf(line, " %63[^:]: %llu %*s %*s %*s %*s %*s %*s %*s %llu",
                       name, &rx, &tx) != 3) continue;
            /* Exclude loopback, containers and tunnels to avoid counting traffic twice. */
            g_autofree char *device = g_build_filename("/sys/class/net", name, "device", NULL);
            if (!g_file_test(device, G_FILE_TEST_EXISTS)) continue;
            sample.received += rx;
            sample.sent += tx;
        }
        fclose(file);
    }
    return sample;
}

static void update_rate(Rate *rate, Counter now, Counter before) {
    const char *unit;
    g_autofree char *value = size_text(now > before ? (now - before) / seconds : 0, &unit);
    gtk_label_set_text(GTK_LABEL(rate->value), value);
    set_text(rate->unit, "%s/s", unit);
}

static void capacity(Metric *metric, double used, double total) {
    const char *u, *t;
    g_autofree char *amount = size_text(used, &u);
    g_autofree char *limit = size_text(total, &t);
    if (g_str_equal(u, t))
        set_text(metric->detail, "%s / %s %s", amount, limit, t);
    else
        set_text(metric->detail, "%s %s / %s %s", amount, u, limit, t);
}

static void size_tip(Metric *metric, const char *name, double bytes) {
    const char *unit;
    g_autofree char *size = size_text(bytes, &unit);
    g_autofree char *tip = g_strdup_printf("%s: %s %s", name, size, unit);
    gtk_widget_set_tooltip_text(metric->box, tip);
}

static void update_storage(void) {
    struct statvfs fs;
    if (statvfs("/", &fs) != 0 || !fs.f_blocks) return;
    double used = fs.f_blocks - fs.f_bfree;
    double available = fs.f_bavail;
    /* Like df, exclude reserved blocks from the space available to this user. */
    if (used + available > 0) push(&storage, 100 * used / (used + available));
    capacity(&storage, used * fs.f_frsize, (double)fs.f_blocks * fs.f_frsize);
    size_tip(&storage, "Available", available * fs.f_frsize);
}

static void update_metrics(Sample now) {
    struct sysinfo info;
    if (sysinfo(&info) == 0)
        set_text(uptime, "%s   /   %d threads   /   up %ldh %02ldm", g_get_host_name(),
                 g_get_num_processors(), info.uptime / 3600, info.uptime / 60 % 60);
    update_storage();
    if (previous.time && now.total > previous.total && now.idle >= previous.idle) {
        double idle = (double)(now.idle - previous.idle) / (now.total - previous.total);
        push(&cpu, 100 * (1 - MIN(1, idle)));
    }
    g_autofree char *temp = temperature(cpu_temp);
    double load[3] = {0};
    getloadavg(load, 3);
    gtk_label_set_text(GTK_LABEL(cpu.detail), temp);
    g_autofree char *tip = g_strdup_printf("Load average: %.2f  %.2f  %.2f", load[0], load[1], load[2]);
    gtk_widget_set_tooltip_text(cpu.box, tip);

    g_autofree char *mem = contents("/proc/meminfo");
    if (mem) {
        Counter total = 0, available = 0, swap = 0, free_swap = 0;
        for (char *line = strtok(mem, "\n"); line; line = strtok(NULL, "\n")) {
            sscanf(line, "MemTotal: %llu", &total);
            sscanf(line, "MemAvailable: %llu", &available);
            sscanf(line, "SwapTotal: %llu", &swap);
            sscanf(line, "SwapFree: %llu", &free_swap);
        }
        if (total) push(&memory, 100. * (total - available) / total);
        capacity(&memory, (total - available) * 1024., total * 1024.);
        size_tip(&memory, "Swap used", (swap - free_swap) * 1024.);
    }
    if (gpu_busy) {
        g_autofree char *busy = contents(gpu_busy);
        if (busy) push(&gpu, g_ascii_strtod(busy, NULL));
        g_autofree char *bytes = contents(gpu_vram);
        g_autofree char *heat = temperature(gpu_temp);
        gtk_label_set_text(GTK_LABEL(gpu.detail), heat);
        if (bytes) size_tip(&gpu, "VRAM used", g_ascii_strtod(bytes, NULL));
    } else if (nv.device) {
        NvUtilization usage;
        NvMemory vram;
        unsigned degrees;
        if (nv.utilization(nv.device, &usage) == 0)
            push(&gpu, usage.gpu);
        else
            gtk_label_set_text(GTK_LABEL(gpu.value), "—");
        if (nv.temperature && nv.temperature(nv.device, 0, &degrees) == 0)
            set_text(gpu.detail, "%u °C", degrees);
        else
            gtk_label_set_text(GTK_LABEL(gpu.detail), "—");
        if (nv.memory && nv.memory(nv.device, &vram) == 0)
            size_tip(&gpu, "VRAM used", vram.used);
        else
            gtk_widget_set_tooltip_text(gpu.box, NULL);
    }
    if (!seconds) return;
    update_rate(&reads, now.read, previous.read);
    update_rate(&writes, now.written, previous.written);
    update_rate(&download, now.received, previous.received);
    update_rate(&upload, now.sent, previous.sent);
}

static gboolean refresh(gpointer data G_GNUC_UNUSED) {
    Sample now = counters();
    seconds = previous.time ? (now.time - previous.time) / 1e6 : 0;
    update_metrics(now);
    previous = now;
    return G_SOURCE_CONTINUE;
}

static guint timer;

static void resume(void) {
    /* The time axis covers the last minute, not a previous visit. */
    previous = (Sample){0};
    cpu.count = gpu.count = 0;
    if (!gpu_busy) open_nvidia();
    gtk_widget_set_visible(gpu.box, gpu_busy || nv.device);
    gtk_label_set_text(GTK_LABEL(cpu.value), "—");
    Rate *rates[] = {&download, &upload, &reads, &writes};
    for (guint i = 0; i < G_N_ELEMENTS(rates); i++) {
        gtk_label_set_text(GTK_LABEL(rates[i]->value), "—");
        gtk_label_set_text(GTK_LABEL(rates[i]->unit), "");
    }
    refresh(NULL);
    timer = g_timeout_add(1000, refresh, NULL);
}

static void pause_sampling(void) {
    g_clear_handle_id(&timer, g_source_remove);
    close_nvidia();
}

GtkWidget *monitor_build(GtkApplication *app) {
    discover_devices();
    window = fuji_window(app, "Fuji performance", NULL);
    g_signal_connect(window, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    gtk_window_set_default_size(GTK_WINDOW(window), 960, 504);
    GtkWidget *panel = fuji_panel(window, 24);
    gtk_widget_set_name(panel, "monitor");
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_container_add(GTK_CONTAINER(panel), header);
    gtk_widget_set_name(fuji_label(header, "Performance", "heading"), "title");
    uptime = fuji_label(header, "", "muted");
    align_right(uptime);
    GtkWidget *graphs = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_box_set_homogeneous(GTK_BOX(graphs), TRUE);
    gtk_box_pack_start(GTK_BOX(panel), graphs, TRUE, TRUE, 0);
    card(graphs, &cpu, UTILIZATION, "CPU");
    card(graphs, &gpu, UTILIZATION, "GPU");

    GtkWidget *meters = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_box_set_homogeneous(GTK_BOX(meters), TRUE);
    gtk_container_add(GTK_CONTAINER(panel), meters);
    card(meters, &memory, CAPACITY, "Memory");
    card(meters, &storage, CAPACITY, "Disk /");

    GtkWidget *rates = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_name(rates, "rates");
    gtk_box_set_homogeneous(GTK_BOX(rates), TRUE);
    gtk_container_add(GTK_CONTAINER(panel), rates);
    rate_column(rates, &download, "↓ Download");
    rate_column(rates, &upload, "↑ Upload");
    rate_column(rates, &reads, "↘ Read");
    rate_column(rates, &writes, "↗ Write");
    gtk_widget_show_all(panel);
    g_signal_connect(window, "show", G_CALLBACK(resume), NULL);
    g_signal_connect(window, "hide", G_CALLBACK(pause_sampling), NULL);
    return window;
}
