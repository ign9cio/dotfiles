#include "control.h"

static GtkWidget *clock_label, *calendar;
static void mark(void);

static gboolean tick(gpointer data G_GNUC_UNUSED) {
    if (!window) return G_SOURCE_REMOVE;
    g_autoptr(GDateTime) now = g_date_time_new_now_local();
    g_autofree char *time = g_date_time_format(now, "%H:%M   %a %d %b");
    gtk_label_set_text(GTK_LABEL(clock_label), time);
    mark();
    g_timeout_add(60000 - g_date_time_get_second(now)*1000 - g_date_time_get_microsecond(now)/1000, tick, NULL);
    return G_SOURCE_REMOVE;
}

static void mark(void) {
    guint year, month;
    gtk_calendar_get_date(GTK_CALENDAR(calendar), &year, &month, NULL);
    g_autoptr(GDateTime) now = g_date_time_new_now_local();
    gtk_calendar_clear_marks(GTK_CALENDAR(calendar));
    if ((int)year == g_date_time_get_year(now) && (int)month + 1 == g_date_time_get_month(now))
        gtk_calendar_mark_day(GTK_CALENDAR(calendar), g_date_time_get_day_of_month(now));
}

static void today(void) {
    g_autoptr(GDateTime) now = g_date_time_new_now_local();
    gtk_calendar_select_month(GTK_CALENDAR(calendar), g_date_time_get_month(now)-1, g_date_time_get_year(now));
    gtk_calendar_select_day(GTK_CALENDAR(calendar), g_date_time_get_day_of_month(now));
    gtk_widget_grab_focus(calendar);
}

static void build(GtkWidget *panel) {
    GtkWidget *header = row(panel);
    clock_label = fuji_label(header, "", "value");
    gtk_widget_set_hexpand(clock_label, TRUE);
    button(header, "Today", G_CALLBACK(today), NULL);
    calendar = gtk_calendar_new();
    gtk_calendar_set_display_options(GTK_CALENDAR(calendar), GTK_CALENDAR_SHOW_HEADING |
        GTK_CALENDAR_SHOW_DAY_NAMES | GTK_CALENDAR_SHOW_WEEK_NUMBERS);
    gtk_widget_set_size_request(calendar, -1, 290);
    gtk_container_add(GTK_CONTAINER(panel), calendar);
    g_signal_connect(calendar, "month-changed", G_CALLBACK(mark), NULL);
    today();
    tick(NULL);
}

int main(void) {
    return control("Calendar", "Calendar", build);
}
