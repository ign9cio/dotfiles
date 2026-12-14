# Build outside the symlinked config tree. Publish only complete executables.
OUT ?= $(or $(XDG_CACHE_HOME),$(HOME)/.cache)/fuji/build
CLIENTS := monitor selector osd
PACKAGES := gtk+-3.0
CFLAGS ?= -O2
CPPFLAGS += -Ilib
WARNINGS := -Wall -Wextra

.PHONY: all $(CLIENTS)
all: $(CLIENTS)
$(CLIENTS): %: $(OUT)/%

$(OUT):
	mkdir -p "$@"

$(OUT)/osd.o $(OUT)/osd: private PACKAGES += gtk-layer-shell-0
$(OUT)/%.o: %.c Makefile | $(OUT)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(shell pkg-config --cflags $(PACKAGES)) -MMD -MP -c $< -o "$@"

$(OUT)/%: $(OUT)/%.o
	$(CC) $(LDFLAGS) $^ $(shell pkg-config --libs $(PACKAGES)) -lm -o "$@.tmp"
	mv -f "$@.tmp" "$@"

.DELETE_ON_ERROR:
.SECONDARY:
-include $(wildcard $(OUT)/*.d)
