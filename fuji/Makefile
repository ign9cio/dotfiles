# Keep objects in the cache; publish complete clients alongside the dispatcher.
PREFIX ?= $(HOME)/.local
OUT ?= $(or $(XDG_CACHE_HOME),$(HOME)/.cache)/fuji/build
CLIENTS := fuji panels osd launcher notifications battery bar xdg-desktop-portal-fuji clipboard auth
OBJ := $(OUT)/obj/src
GTK := gtk+-3.0
LIB := $(addprefix lib/,theme catalog font ui events preferences)
SETTINGS := settings overview network bluetooth audio power appearance preview assets shell shortcuts
PANELS := panels control monitor calendar media session region

# Paths are relative to src/, without .c. Mirror them under obj/ so
# that two clients may have a source file with the same name.
fuji_SOURCES := main cli/level cli/reload cli/screenshot
panels_SOURCES := $(addprefix panels/,$(PANELS)) $(addprefix panels/settings/,$(SETTINGS))
osd_SOURCES := services/osd
launcher_SOURCES := services/launcher
notifications_SOURCES := notifications/notifications
battery_SOURCES := services/battery
bar_SOURCES := $(addprefix bar/,bar bar-workspaces bar-tray bar-status)
xdg-desktop-portal-fuji_SOURCES := $(addprefix portal/,xdg-desktop-portal-fuji portal-files portal-dialogs portal-print)
clipboard_SOURCES := $(addprefix clipboard/,clipboard clip-watch clip-preview)
auth_SOURCES := services/auth

fuji_PACKAGES := gio-2.0 json-glib-1.0
panels_PACKAGES := $(GTK) gtk-layer-shell-0 libpulse-mainloop-glib wireplumber-0.5 libnm upower-glib playerctl libsoup-3.0
osd_PACKAGES := $(GTK) gtk-layer-shell-0
launcher_PACKAGES := $(GTK) gio-unix-2.0
notifications_PACKAGES := $(GTK) gtk-layer-shell-0 gio-unix-2.0
battery_PACKAGES := gio-2.0 upower-glib
bar_PACKAGES := $(GTK) gtk-layer-shell-0 json-glib-1.0 dbusmenu-gtk3-0.4 libpulse-mainloop-glib upower-glib libnm
xdg-desktop-portal-fuji_PACKAGES := gtk+-unix-print-3.0 gio-unix-2.0
clipboard_PACKAGES := $(GTK) wayland-client
auth_PACKAGES := $(GTK) polkit-agent-1
CFLAGS ?= -O2
CPPFLAGS += -Isrc/lib -Isrc/panels
WARNINGS := -Wall -Wextra

.PHONY: all build install $(CLIENTS)
all: $(CLIENTS)
install: all
	install -d "$(PREFIX)/lib/fuji" "$(PREFIX)/bin"
	set -e; for client in $(CLIENTS); do \
		target="$(PREFIX)/lib/fuji/$$client"; \
		install -m755 "$(OUT)/$$client" "$$target.new"; mv -fT "$$target.new" "$$target"; \
	done
	@dest="$(PREFIX)/bin/fuji"; if test -e "$$dest" && ! test -L "$$dest"; then \
		echo "Refusing to overwrite $$dest" >&2; exit 1; fi
	ln -sfnT ../lib/fuji/fuji "$(PREFIX)/bin/fuji"

build: | $(OUT)
	flock "$(OUT).lock" $(MAKE) --no-print-directory -j4 install
	"$(OUT)/fuji" init
	"$(OUT)/panels" --cache
$(CLIENTS): %: $(OUT)/%

$(OUT):
	mkdir -p "$@"

DATA_CONTROL := $(shell pkg-config --variable=pkgdatadir wayland-protocols)/staging/ext-data-control/ext-data-control-v1.xml
$(OUT)/data-control.h: $(DATA_CONTROL) | $(OUT)
	wayland-scanner client-header "$<" "$@"
$(OBJ)/clipboard/clip-watch.o: private CPPFLAGS += -I$(OUT)
$(OBJ)/clipboard/clip-watch.o: $(OUT)/data-control.h
$(OUT)/data-control.c: $(DATA_CONTROL) | $(OUT)
	wayland-scanner private-code "$<" "$@"
$(OBJ)/data-control.o: $(OUT)/data-control.c
	mkdir -p "$(@D)"
	$(CC) $(CFLAGS) $(WARNINGS) $(shell pkg-config --cflags wayland-client) -c "$<" -o "$@"
$(OUT)/clipboard: $(OBJ)/data-control.o

$(OBJ)/%.o: src/%.c Makefile
	mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(shell pkg-config --cflags $(PACKAGES)) -MMD -MP -c $< -o "$@"

objects = $(addprefix $(OBJ)/,$(addsuffix .o,$(1)))
$(OUT)/libfuji.a: PACKAGES := $(GTK)
$(OUT)/libfuji.a: $(call objects,$(LIB))
	$(AR) rcs $@.tmp $^
	mv -f "$@.tmp" "$@"

# Each client passes its pkg-config dependencies down to its own objects.
define client_rules
$(OUT)/$(1): PACKAGES := $($(1)_PACKAGES)
$(OUT)/$(1): $(call objects,$($(1)_SOURCES)) $(OUT)/libfuji.a
endef
$(foreach name,$(CLIENTS),$(eval $(call client_rules,$(name))))
$(addprefix $(OUT)/,$(CLIENTS)):
	$(CC) $(LDFLAGS) $(filter %.o,$^) $(OUT)/libfuji.a $(shell pkg-config --libs $(PACKAGES)) -lm -o "$@.tmp"
	mv -f "$@.tmp" "$@"

.DELETE_ON_ERROR:
.SECONDARY:
SOURCES := $(LIB) $(foreach name,$(CLIENTS),$($(name)_SOURCES))
-include $(addprefix $(OBJ)/,$(addsuffix .d,$(SOURCES)))

.PHONY: check check-portal check-panels
check-panels: $(OUT)/panels $(OUT)/fuji
	dbus-run-session --config-file=tests/session.conf -- python3 tests/panels.py "$(abspath $(OUT))"

check-portal: $(OUT)/xdg-desktop-portal-fuji
	dbus-run-session --config-file=tests/session.conf -- python3 tests/portal.py "$(abspath $<)"

check: all $(OUT)/test-theme
	bash tests/theme.sh "$(abspath $(OUT))/test-theme"
	bash tests/actions.sh "$(abspath $(OUT))/fuji"

$(OUT)/test-theme: tests/theme.c $(OUT)/libfuji.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(LDFLAGS) $^ $(shell pkg-config --cflags --libs gio-2.0) -o "$@"
