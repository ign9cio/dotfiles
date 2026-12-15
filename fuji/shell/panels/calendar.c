#include "control.h"

static GtkWidget *clock_label, *month, *date, *week, *days[42];
static GDateTime *selected;
static guint timer;
static int offset;

/* Represent local calendar dates at UTC midnight to avoid DST transitions. */
static GDateTime *local_date(void) {
    g_autoptr(GDateTime) now = g_date_time_new_now_local();
    int y, m, d;
    g_date_time_get_ymd(now, &y, &m, &d);
    return g_date_time_new_utc(y, m, d, 0, 0, 0);
}

static void style(GtkWidget *day, const char *name, gboolean enabled) {
    GtkStyleContext *css = gtk_widget_get_style_context(day);
    if (enabled) gtk_style_context_add_class(css, name);
    else gtk_style_context_remove_class(css, name);
}

static void select_date(GDateTime *next) {
    if (!next) return;
    g_clear_pointer(&selected, g_date_time_unref);
    selected = next;
    g_autoptr(GDateTime) today = local_date();
    g_autofree char *heading = g_date_time_format(selected, "%B %Y");
    g_autofree char *description = g_date_time_format(selected, "%A, %-d %B");
    g_autofree char *number = g_strdup_printf("Week %d", g_date_time_get_week_of_year(selected));
    gtk_label_set_text(GTK_LABEL(month), heading);
    gtk_label_set_text(GTK_LABEL(date), description);
    gtk_label_set_text(GTK_LABEL(week), number);
    int day = g_date_time_get_day_of_month(selected);
    g_autoptr(GDateTime) first = g_date_time_add_days(selected, 1 - day);
    offset = day - 1 + g_date_time_get_day_of_week(first) - 1;
    for (int i = 0; i < 42; i++) {
        g_autoptr(GDateTime) cell = g_date_time_add_days(selected, i - offset);
        gtk_widget_set_sensitive(days[i], cell != NULL);
        gtk_widget_set_can_focus(days[i], i == offset);
        char text[4] = "";
        if (cell) g_snprintf(text, sizeof text, "%d", g_date_time_get_day_of_month(cell));
        gtk_button_set_label(GTK_BUTTON(days[i]), text);
        style(days[i], "outside", cell && g_date_time_get_month(cell) != g_date_time_get_month(selected));
        style(days[i], "today", cell && g_date_time_equal(cell, today));
        style(days[i], "active", i == offset);
    }
    gtk_widget_grab_focus(days[offset]);
}

static gboolean tick(gpointer data G_GNUC_UNUSED) {
    g_autoptr(GDateTime) now = g_date_time_new_now_local();
    g_autofree char *time = g_date_time_format(now, "%H:%M");
    gtk_label_set_text(GTK_LABEL(clock_label), time);
    if (!g_date_time_get_hour(now) && !g_date_time_get_minute(now))
        select_date(g_date_time_ref(selected));
    timer = g_timeout_add(60000 - g_date_time_get_second(now)*1000 - g_date_time_get_microsecond(now)/1000, tick, NULL);
    return G_SOURCE_REMOVE;
}

static void pick(GtkButton *b G_GNUC_UNUSED, gpointer index) {
    select_date(g_date_time_add_days(selected, GPOINTER_TO_INT(index) - offset));
}

static void navigate(GtkButton *b G_GNUC_UNUSED, gpointer direction) {
    select_date(direction ? g_date_time_add_months(selected, GPOINTER_TO_INT(direction)) : local_date());
}

static gboolean keys(GtkWidget *w G_GNUC_UNUSED, GdkEventKey *event, gpointer data G_GNUC_UNUSED) {
    int delta;
    switch (event->keyval) {
    case GDK_KEY_Left: delta = -1; break;
    case GDK_KEY_Right: delta = 1; break;
    case GDK_KEY_Up: delta = -7; break;
    case GDK_KEY_Down: delta = 7; break;
    case GDK_KEY_Page_Up: select_date(g_date_time_add_months(selected, -1)); return TRUE;
    case GDK_KEY_Page_Down: select_date(g_date_time_add_months(selected, 1)); return TRUE;
    case GDK_KEY_t: case GDK_KEY_T: select_date(local_date()); return TRUE;
    default: return FALSE;
    }
    select_date(g_date_time_add_days(selected, delta));
    return TRUE;
}

static void build(GtkWidget *panel) {
    clock_label = fuji_label(panel_header(panel, "dates", 498), "", "highlight");
    GtkWidget *nav = row(panel);
    gtk_widget_set_name(nav, "month");
    month = caption(nav, "");
    gtk_widget_set_tooltip_text(button(nav, "", G_CALLBACK(navigate), GINT_TO_POINTER(-1)), "Previous month");
    button(nav, "Today", G_CALLBACK(navigate), NULL);
    gtk_widget_set_tooltip_text(button(nav, "", G_CALLBACK(navigate), GINT_TO_POINTER(1)), "Next month");
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 4);
    gtk_container_add(GTK_CONTAINER(panel), grid);
    const char *names[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    for (int i = 0; i < 7; i++)
        gtk_grid_attach(GTK_GRID(grid), fuji_label(NULL, names[i], "muted"), i, 0, 1, 1);
    GtkWidget *divider = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_grid_attach(GTK_GRID(grid), divider, 0, 1, 7, 1);
    for (int i = 0; i < 42; i++) {
        days[i] = gtk_button_new_with_label("");
        gtk_grid_attach(GTK_GRID(grid), days[i], i % 7, i / 7 + 2, 1, 1);
        g_signal_connect(days[i], "clicked", G_CALLBACK(pick), GINT_TO_POINTER(i));
    }
    GtkWidget *line = row(panel);
    date = fuji_label(line, "", "highlight");
    gtk_widget_set_hexpand(date, TRUE);
    week = fuji_label(line, "", "muted");
    panel_footer(panel, "Arrows  Navigate     T  Today");
    g_signal_connect(gtk_widget_get_toplevel(panel), "key-press-event", G_CALLBACK(keys), NULL);
    select_date(local_date());
    tick(NULL);
}

static void closed(void) {
    g_clear_handle_id(&timer, g_source_remove);
    g_clear_pointer(&selected, g_date_time_unref);
}

GtkWidget *calendar_build(GtkApplication *app) {
    GtkWidget *window = control(app, "Calendar", build);
    g_signal_connect(window, "destroy", G_CALLBACK(closed), NULL);
    return window;
}
