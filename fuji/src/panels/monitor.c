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

#define HISTORY 61 /* One sample at each end of a 60-second interval. */
typedef unsigned long long Counter;

enum chart_type { UTILIZATION, CAPACITY };
typedef struct {
    GtkWidget *value, *chart, *detail, *box;
    GtkWidget *model, *start, *clock, *summary, *power;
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
static char *gpu_total, *gpu_clock, *gpu_power;
static double last_energy = -1;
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
    int (*name)(NvDevice, char *, unsigned);
    int (*clock)(NvDevice, unsigned, unsigned *);
    int (*power)(NvDevice, unsigned *);
    int (*fan)(NvDevice, unsigned *);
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
    nv.name = dlsym(nv.library, "nvmlDeviceGetName");
    nv.clock = dlsym(nv.library, "nvmlDeviceGetClockInfo");
    nv.power = dlsym(nv.library, "nvmlDeviceGetPowerUsage");
    nv.fan = dlsym(nv.library, "nvmlDeviceGetFanSpeed");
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

/* Start with a short time axis, then grow it to a minute. The first CPU
 * sample needs two ticks, so align both plots to the longer history. */
static unsigned graph_span(void) {
    unsigned samples = MAX(cpu.count, gpu.count);
    return MAX(6u, samples) - 1;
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
    double step = (w - 6) / graph_span();
    double left = w - 3 - step * (metric->count - 1);
    double y = 0, top = h / 2;
    for (unsigned i = 0; i < metric->count; i++) {
        y = h - 4 - (h - 8) * metric->samples[i] / 100;
        top = MIN(top, y);
        cairo_line_to(cr, left + step * i, y);
    }
    gdk_cairo_set_source_rgba(cr, &color);
    cairo_set_line_width(cr, 1.8);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_stroke_preserve(cr);
    cairo_line_to(cr, w - 3, h);
    cairo_line_to(cr, left, h);
    cairo_pattern_t *fade = cairo_pattern_create_linear(0, top, 0, h);
    cairo_pattern_add_color_stop_rgba(fade, 0, color.red, color.green, color.blue, .32);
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
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    metric->box = box;
    metric->type = type;
    gtk_style_context_add_class(gtk_widget_get_style_context(box), graph ? "graph" : "capacity");
    gtk_container_add(GTK_CONTAINER(row), box);
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, graph ? 12 : 18);
    gtk_container_add(GTK_CONTAINER(box), header);
    GtkWidget *title = gtk_box_new(GTK_ORIENTATION_VERTICAL, 1);
    gtk_widget_set_valign(title, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(header), title, TRUE, TRUE, 0);
    fuji_label(title, name, "heading");
    if (graph) {
        gtk_widget_set_margin_bottom(header, 4);
        metric->model = fuji_label(title, "—", "model");
        gtk_label_set_ellipsize(GTK_LABEL(metric->model), PANGO_ELLIPSIZE_END);
    }
    metric->detail = fuji_label(header, "—", "detail");
    metric->value = fuji_label(header, "—", "value");
    gtk_label_set_xalign(GTK_LABEL(metric->value), 1);
    metric->chart = gtk_drawing_area_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(metric->chart), "sparkline");
    gtk_widget_set_size_request(metric->chart, -1, graph ? 56 : 10);
    g_signal_connect(metric->chart, "draw", G_CALLBACK(plot), metric);
    gtk_box_pack_start(GTK_BOX(box), metric->chart, graph, TRUE, 0);
    if (graph) {
        GtkWidget *axis = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
        gtk_container_add(GTK_CONTAINER(box), axis);
        metric->start = fuji_label(axis, "", "muted");
        align_right(fuji_label(axis, "Now", "muted"));
        GtkWidget *strip = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_style_context_add_class(gtk_widget_get_style_context(strip), "readings");
        gtk_container_add(GTK_CONTAINER(box), strip);
        metric->clock = fuji_label(strip, "—", NULL);
        metric->summary = fuji_label(NULL, "—", NULL);
        gtk_box_set_center_widget(GTK_BOX(strip), metric->summary);
        metric->power = fuji_label(NULL, "—", NULL);
        gtk_box_pack_end(GTK_BOX(strip), metric->power, FALSE, FALSE, 0);
    }
}

static void rate_column(GtkWidget *row, Rate *rate, const char *title) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_container_add(GTK_CONTAINER(row), box);
    fuji_label(box, title, "muted");
    GtkWidget *reading = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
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

static double reading(const char *path) {
    g_autofree char *data = contents(path);
    if (!data) return -1;
    char *end;
    double value = g_ascii_strtod(data, &end);
    return end == data ? -1 : value;
}

/* Only the strip mixes dim captions and values within a single label. */
#define CAPTION(text) "<span alpha='70%%' weight='normal'>" text "</span>"

static void set_stat(GtkWidget *label, const char *format, ...) G_GNUC_PRINTF(2, 3);
static void set_stat(GtkWidget *label, const char *format, ...) {
    va_list args;
    va_start(args, format);
    g_autofree char *markup = g_markup_vprintf_escaped(format, args);
    va_end(args);
    gtk_label_set_markup(GTK_LABEL(label), markup);
}

static void show_clock(Metric *metric, double ghz) {
    if (ghz >= 0) set_stat(metric->clock, "%.2f " CAPTION("GHz"), ghz);
    else gtk_label_set_text(GTK_LABEL(metric->clock), "—");
}

static void show_model(Metric *metric, const char *name) {
    /* Ryzen model strings repeat the core count already shown below the plot. */
    g_autofree char *short_name = NULL;
    if (metric == &cpu && g_str_has_suffix(name, "-Core Processor")) {
        g_autoptr(GRegex) suffix = g_regex_new(" [0-9]+-Core Processor$", 0, 0, NULL);
        short_name = g_regex_replace_literal(suffix, name, -1, 0, "", 0, NULL);
    }
    gtk_label_set_text(GTK_LABEL(metric->model), short_name ? short_name : name);
    gtk_widget_set_tooltip_text(metric->model, name);
}

static void cpu_info(gboolean identify) {
    g_autofree char *info = contents("/proc/cpuinfo");
    g_autoptr(GHashTable) cores = NULL;
    if (identify) cores = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    int package = 0, threads = 0, clocks = 0;
    double mhz = 0;
    gboolean named = FALSE;
    for (char *line = info ? strtok(info, "\n") : NULL; line; line = strtok(NULL, "\n")) {
        char *value = strchr(line, ':');
        if (!value) continue;
        *value++ = 0;
        g_strstrip(line);
        g_strstrip(value);
        if (g_str_equal(line, "cpu MHz")) {
            mhz += g_ascii_strtod(value, NULL);
            clocks++;
        } else if (identify) {
            if (!named && g_str_equal(line, "model name")) {
                show_model(&cpu, value);
                named = TRUE;
            } else if (g_str_equal(line, "processor")) threads++;
            else if (g_str_equal(line, "physical id")) package = atoi(value);
            else if (g_str_equal(line, "core id"))
                g_hash_table_add(cores, g_strdup_printf("%d:%s", package, value));
        }
    }
    if (identify) {
        if (g_hash_table_size(cores))
            set_stat(cpu.summary, "%u " CAPTION("cores  ·") "  %d " CAPTION("threads"),
                     g_hash_table_size(cores), threads);
        else set_stat(cpu.summary, "%d " CAPTION("threads"), g_get_num_processors());
    }
    show_clock(&cpu, clocks ? mhz / clocks / 1000 : -1);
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
        gpu_total = g_build_filename(dir, "mem_info_vram_total", NULL);
        g_autofree char *product = g_build_filename(dir, "product_name", NULL);
        g_autofree char *name = contents(product);
        show_model(&gpu, name ? g_strstrip(name) : "DRM graphics");
        g_autofree char *pattern = g_build_filename(dir, "hwmon/*/temp1_input", NULL);
        glob(pattern, 0, NULL, &files);
        if (files.gl_pathc) {
            gpu_temp = g_strdup(files.gl_pathv[0]);
            g_autofree char *hwmon = g_path_get_dirname(gpu_temp);
            gpu_clock = g_build_filename(hwmon, "freq1_input", NULL);
            gpu_power = g_build_filename(hwmon, "power1_average", NULL);
        }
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

static void show_vram(double used, double total) {
    const double gib = 1024. * 1024 * 1024;
    if (used < 0) {
        gtk_label_set_text(GTK_LABEL(gpu.summary), "—");
        gtk_widget_set_tooltip_text(gpu.box, NULL);
        return;
    }
    if (total > 0)
        set_stat(gpu.summary, CAPTION("VRAM") "  %.1f / %.1f " CAPTION("GiB"), used / gib, total / gib);
    else set_stat(gpu.summary, CAPTION("VRAM") "  %.1f " CAPTION("GiB"), used / gib);
    size_tip(&gpu, "VRAM used", used);
}

static void update_metrics(Sample now) {
    struct sysinfo info;
    if (sysinfo(&info) == 0)
        set_text(uptime, "%s   /   up %ldh %02ldm", g_get_host_name(),
                 info.uptime / 3600, info.uptime / 60 % 60);
    update_storage();
    if (previous.time && now.total > previous.total && now.idle >= previous.idle) {
        double idle = (double)(now.idle - previous.idle) / (now.total - previous.total);
        push(&cpu, 100 * (1 - MIN(1, idle)));
    }
    g_autofree char *temp = temperature(cpu_temp);
    double load[3] = {0};
    getloadavg(load, 3);
    cpu_info(!previous.time);
    double energy = reading("/sys/class/powercap/intel-rapl:0/energy_uj");
    if (seconds > 0 && last_energy >= 0 && energy >= last_energy)
        set_stat(cpu.power, "%.0f " CAPTION("W"), (energy - last_energy) / 1e6 / seconds);
    else set_stat(cpu.power, CAPTION("Load") "  %.2f", load[0]);
    last_energy = energy;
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
        show_vram(reading(gpu_vram), reading(gpu_total));
        show_clock(&gpu, reading(gpu_clock) / 1e9);
        double power = reading(gpu_power);
        if (power >= 0) set_stat(gpu.power, "%.0f " CAPTION("W"), power / 1e6);
        else gtk_label_set_text(GTK_LABEL(gpu.power), "—");
        g_autofree char *heat = temperature(gpu_temp);
        gtk_label_set_text(GTK_LABEL(gpu.detail), heat);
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
            show_vram(vram.used, vram.total);
        else show_vram(-1, -1);
        unsigned mhz, mw, fan;
        show_clock(&gpu, nv.clock && !nv.clock(nv.device, 0, &mhz) ? mhz / 1000. : -1);
        if (nv.power && !nv.power(nv.device, &mw))
            set_stat(gpu.power, "%.0f " CAPTION("W"), mw / 1000.);
        else if (nv.fan && !nv.fan(nv.device, &fan))
            set_stat(gpu.power, CAPTION("Fan") "  %u%%", fan);
        else gtk_label_set_text(GTK_LABEL(gpu.power), "—");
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
    set_text(cpu.start, "−%u s", graph_span());
    set_text(gpu.start, "−%u s", graph_span());
    previous = now;
    return G_SOURCE_CONTINUE;
}

static guint timer;

static void resume(void) {
    /* The time axis covers the last minute, not a previous visit. */
    previous = (Sample){0};
    cpu.count = gpu.count = 0;
    if (!gpu_busy) open_nvidia();
    if (nv.device) {
        char name[128] = {0};
        show_model(&gpu, nv.name && !nv.name(nv.device, name, sizeof name) ? name : "NVIDIA");
    }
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
    window = fuji_window(app, "Fuji performance", NULL);
    g_signal_connect(window, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    gtk_window_set_default_size(GTK_WINDOW(window), 960, 504);
    GtkWidget *panel = fuji_panel(window, 20);
    gtk_widget_set_name(panel, "monitor");
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_container_add(GTK_CONTAINER(panel), header);
    gtk_widget_set_name(fuji_label(header, "Performance", "heading"), "title");
    uptime = fuji_label(header, "", "muted");
    align_right(uptime);
    GtkWidget *graphs = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 24);
    gtk_box_set_homogeneous(GTK_BOX(graphs), TRUE);
    gtk_box_pack_start(GTK_BOX(panel), graphs, TRUE, TRUE, 0);
    card(graphs, &cpu, UTILIZATION, "CPU");
    card(graphs, &gpu, UTILIZATION, "GPU");
    discover_devices();

    GtkWidget *meters = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 24);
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
