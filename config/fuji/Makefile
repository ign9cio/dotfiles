# Build outside the symlinked config tree. Publish only complete executables.
OUT ?= $(or $(XDG_CACHE_HOME),$(HOME)/.cache)/fuji/build
CLIENTS := monitor selector osd launcher notifications
PACKAGES := gtk+-3.0
CFLAGS ?= -O2
CPPFLAGS += -Ilib
WARNINGS := -Wall -Wextra

.PHONY: all $(CLIENTS)
all: $(CLIENTS)
$(CLIENTS): %: $(OUT)/%

$(OUT)/lib:
	mkdir -p "$@"

$(OUT)/osd.o $(OUT)/osd $(OUT)/notifications.o $(OUT)/notifications: private PACKAGES += gtk-layer-shell-0
$(OUT)/launcher.o $(OUT)/notifications.o: private PACKAGES += gio-unix-2.0
$(OUT)/%.o: %.c Makefile | $(OUT)/lib
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(shell pkg-config --cflags $(PACKAGES)) -MMD -MP -c $< -o "$@"

$(OUT)/libfuji.a: $(OUT)/lib/theme.o $(OUT)/lib/ui.o
	$(AR) rcs $@ $^

$(OUT)/%: $(OUT)/%.o $(OUT)/libfuji.a
	$(CC) $(LDFLAGS) $^ $(shell pkg-config --libs $(PACKAGES)) -lm -o "$@.tmp"
	mv -f "$@.tmp" "$@"

.DELETE_ON_ERROR:
.SECONDARY:
-include $(wildcard $(OUT)/*.d $(OUT)/lib/*.d)

.PHONY: check
check: all $(OUT)/test-theme
	bash tests/theme.sh "$(abspath $(OUT))/test-theme"

$(OUT)/test-theme: tests/theme.c $(OUT)/libfuji.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(LDFLAGS) $^ $(shell pkg-config --cflags --libs gio-2.0) -o "$@"
