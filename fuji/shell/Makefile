# Build outside the symlinked config tree. Publish only complete executables.
OUT ?= $(or $(XDG_CACHE_HOME),$(HOME)/.cache)/fuji/build
CLIENTS := fuji panels osd launcher notifications battery bar xdg-desktop-portal-fuji clipboard auth
vpath %.c panels panels/settings bar clipboard notifications portal services
PACKAGES := gtk+-3.0
CFLAGS ?= -O2
CPPFLAGS += -Ilib -Ipanels
WARNINGS := -Wall -Wextra

.PHONY: all build install $(CLIENTS)
all: $(CLIENTS)
install: all
	install -Dm755 -t "$(DESTDIR)/usr/lib/fuji" $(addprefix $(OUT)/,$(CLIENTS))
	install -d "$(DESTDIR)/usr/bin"
	ln -s ../lib/fuji/fuji "$(DESTDIR)/usr/bin/fuji"

build: | $(OUT)/lib
	flock "$(OUT).lock" $(MAKE) --no-print-directory -j4 all
	"$(OUT)/fuji" init
	"$(OUT)/panels" --cache
	touch "$(OUT)/.ready"
$(CLIENTS): %: $(OUT)/%

$(OUT)/lib:
	mkdir -p "$@"

$(OUT)/fuji.o $(OUT)/fuji: private PACKAGES := gio-2.0 json-glib-1.0
$(OUT)/osd.o $(OUT)/osd $(OUT)/notifications.o $(OUT)/notifications: private PACKAGES += gtk-layer-shell-0
$(OUT)/region.o $(OUT)/panels: private PACKAGES += gtk-layer-shell-0
$(OUT)/auth.o $(OUT)/auth: private PACKAGES += polkit-agent-1
CLIP_OBJECTS := $(OUT)/clip-watch.o $(OUT)/clip-preview.o $(OUT)/data-control.o
$(OUT)/clipboard.o $(OUT)/clipboard $(CLIP_OBJECTS): private PACKAGES += wayland-client
$(OUT)/clipboard: $(CLIP_OBJECTS)
DATA_CONTROL := $(shell pkg-config --variable=pkgdatadir wayland-protocols)/staging/ext-data-control/ext-data-control-v1.xml
$(OUT)/data-control.h: $(DATA_CONTROL) | $(OUT)/lib
	wayland-scanner client-header "$<" "$@"
$(OUT)/clip-watch.o: private CPPFLAGS += -I$(OUT)
$(OUT)/clip-watch.o: $(OUT)/data-control.h
$(OUT)/data-control.c: $(DATA_CONTROL) | $(OUT)/lib
	wayland-scanner private-code "$<" "$@"
$(OUT)/data-control.o: $(OUT)/data-control.c
	$(CC) $(CFLAGS) $(WARNINGS) $(shell pkg-config --cflags wayland-client) -c "$<" -o "$@"
$(OUT)/launcher.o $(OUT)/notifications.o: private PACKAGES += gio-unix-2.0
$(OUT)/audio.o $(OUT)/panels: private PACKAGES += libpulse-mainloop-glib wireplumber-0.5
$(OUT)/network.o $(OUT)/panels: private PACKAGES += libnm
$(OUT)/power.o $(OUT)/panels: private PACKAGES += upower-glib
$(OUT)/panels: $(addprefix $(OUT)/,control.o settings.o appearance.o preview.o audio.o network.o bluetooth.o power.o monitor.o calendar.o media.o session.o region.o assets.o)
$(OUT)/battery.o $(OUT)/battery: private PACKAGES := gio-2.0 upower-glib
$(OUT)/media.o $(OUT)/panels: private PACKAGES += playerctl libsoup-3.0
BAR_OBJECTS := $(OUT)/bar-workspaces.o $(OUT)/bar-tray.o $(OUT)/bar-status.o
$(OUT)/bar.o $(OUT)/bar $(BAR_OBJECTS): private PACKAGES += gtk-layer-shell-0 json-glib-1.0 dbusmenu-gtk3-0.4 libpulse-mainloop-glib upower-glib libnm
$(OUT)/bar: $(BAR_OBJECTS)
PORTAL_OBJECTS := $(OUT)/portal-files.o $(OUT)/portal-dialogs.o $(OUT)/portal-print.o
$(OUT)/xdg-desktop-portal-fuji.o $(OUT)/xdg-desktop-portal-fuji $(PORTAL_OBJECTS): private PACKAGES += gtk+-unix-print-3.0 gio-unix-2.0
$(OUT)/xdg-desktop-portal-fuji: $(PORTAL_OBJECTS)
$(OUT)/%.o: %.c Makefile | $(OUT)/lib
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(shell pkg-config --cflags $(PACKAGES)) -MMD -MP -c $< -o "$@"

$(OUT)/libfuji.a: $(OUT)/lib/theme.o $(OUT)/lib/catalog.o $(OUT)/lib/font.o $(OUT)/lib/ui.o $(OUT)/lib/events.o $(OUT)/lib/preferences.o
	$(AR) rcs $@.tmp $^
	mv -f "$@.tmp" "$@"

$(OUT)/%: $(OUT)/%.o $(OUT)/libfuji.a
	$(CC) $(LDFLAGS) $(filter %.o,$^) $(OUT)/libfuji.a $(shell pkg-config --libs $(PACKAGES)) -lm -o "$@.tmp"
	mv -f "$@.tmp" "$@"

.DELETE_ON_ERROR:
.SECONDARY:
-include $(wildcard $(OUT)/*.d $(OUT)/lib/*.d)

.PHONY: check check-portal check-panels
check-panels: $(OUT)/panels $(OUT)/fuji
	dbus-run-session --config-file=tests/session.conf -- python3 tests/panels.py "$(abspath $(OUT))"

check-portal: $(OUT)/xdg-desktop-portal-fuji
	dbus-run-session --config-file=tests/session.conf -- python3 tests/portal.py "$(abspath $<)"

check: all $(OUT)/test-theme
	bash tests/theme.sh "$(abspath $(OUT))/test-theme"

$(OUT)/test-theme: tests/theme.c $(OUT)/libfuji.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(LDFLAGS) $^ $(shell pkg-config --cflags --libs gio-2.0) -o "$@"
