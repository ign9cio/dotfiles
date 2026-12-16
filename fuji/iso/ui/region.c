#include "installer.h"
#include <unicode/uloc.h>
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbregistry.h>

static void languages(Picker *p) {
    g_autofree char *supported = NULL;
    if (!g_file_get_contents("/usr/share/i18n/SUPPORTED", &supported, NULL, NULL)) return;
    g_auto(GStrv) lines = g_strsplit(supported, "\n", -1);
    for (int i = 0; lines[i]; i++) {
        if (!g_str_has_suffix(lines[i], " UTF-8") || !strchr(lines[i], '_') || strchr(lines[i], '@')) continue;
        *strchr(lines[i], ' ') = '\0';
        UChar display[256];
        UErrorCode status = U_ZERO_ERROR;
        int n = uloc_getDisplayName(lines[i], "en", display, G_N_ELEMENTS(display), &status);
        if (U_FAILURE(status)) continue;
        g_autofree char *name = g_utf16_to_utf8(display, n, NULL, NULL, NULL);
        picker_add(p, lines[i], name ? name : lines[i]);
    }
    picker_select(p, "en_US.UTF-8");
}

static void zones(Picker *p) {
    picker_add(p, "UTC", "UTC");
    g_autofree char *contents = NULL;
    if (g_file_get_contents("/usr/share/zoneinfo/zone.tab", &contents, NULL, NULL)) {
        g_auto(GStrv) lines = g_strsplit(contents, "\n", -1);
        for (int i = 0; lines[i]; i++) {
            if (lines[i][0] == '#') continue;
            g_auto(GStrv) fields = g_strsplit(lines[i], "\t", 4);
            if (g_strv_length(fields) < 3) continue;
            g_auto(GStrv) parts = g_strsplit(fields[2], "/", -1);
            g_autofree char *name = g_strjoinv(" / ", parts);
            picker_add(p, fields[2], g_strdelimit(name, "_", ' '));
        }
    }
    g_autoptr(GTimeZone) local = g_time_zone_new_local();
    picker_select(p, g_time_zone_get_identifier(local));
    if (!picker_value(p)) picker_select(p, "UTC");
}

static void layout_changed(GtkLabel *label G_GNUC_UNUSED, GParamSpec *spec G_GNUC_UNUSED, Region *r) {
    struct xkb_context *context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    struct xkb_rule_names names = {.layout = picker_value(&r->keyboard)};
    struct xkb_keymap *map = xkb_keymap_new_from_names(context, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);
    region_clear(r);
    if (map) r->keys = xkb_state_new(map);
    xkb_keymap_unref(map);
    xkb_context_unref(context);
    gtk_entry_set_text(GTK_ENTRY(r->test), "");
}

/* Test the target keymap without changing the live console or Cage's keymap. */
static gboolean type_key(GtkWidget *entry, GdkEventKey *event, Region *r) {
    if (!r->keys || event->state & (GDK_CONTROL_MASK | GDK_SUPER_MASK)) return FALSE;
    xkb_state_update_mask(r->keys, event->state & (GDK_SHIFT_MASK | GDK_MOD5_MASK),
                          0, event->state & GDK_LOCK_MASK, 0, 0, 0);
    char text[64];
    int n = xkb_state_key_get_utf8(r->keys, event->hardware_keycode, text, sizeof text);
    if (n < 1 || n >= (int)sizeof text || g_unichar_iscntrl(g_utf8_get_char(text))) return FALSE;
    GtkEditable *edit = GTK_EDITABLE(entry);
    gtk_editable_delete_selection(edit);
    int pos = gtk_editable_get_position(edit);
    gtk_editable_insert_text(edit, text, n, &pos);
    gtk_editable_set_position(edit, pos);
    return TRUE;
}

void region_init(Region *r, GtkWidget *box) {
    picker_init(&r->language, box, "Language");
    languages(&r->language);
    picker_init(&r->keyboard, box, "Keyboard layout");
    struct rxkb_context *registry = rxkb_context_new(RXKB_CONTEXT_NO_FLAGS);
    if (rxkb_context_parse_default_ruleset(registry)) {
        for (struct rxkb_layout *l = rxkb_layout_first(registry); l; l = rxkb_layout_next(l)) {
            if (!rxkb_layout_get_variant(l))
                picker_add(&r->keyboard, rxkb_layout_get_name(l), rxkb_layout_get_description(l));
        }
    }
    rxkb_context_unref(registry);
    r->test = gtk_entry_new();
    style(r->test, "test");
    gtk_entry_set_icon_from_icon_name(GTK_ENTRY(r->test), GTK_ENTRY_ICON_PRIMARY, "input-keyboard-symbolic");
    gtk_entry_set_placeholder_text(GTK_ENTRY(r->test), "Test your keyboard here");
    gtk_container_add(GTK_CONTAINER(box), r->test);
    g_signal_connect(r->test, "key-press-event", G_CALLBACK(type_key), r);
    g_signal_connect(r->keyboard.label, "notify::label", G_CALLBACK(layout_changed), r);
    picker_select(&r->keyboard, "us");
    picker_init(&r->zone, box, "Time zone");
    zones(&r->zone);
}

void region_clear(Region *r) {
    g_clear_pointer(&r->keys, xkb_state_unref);
}
