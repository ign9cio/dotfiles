OUT ?= $(or $(XDG_CACHE_HOME),$(HOME)/.cache)/fuji/iso
CFLAGS ?= -O2
PACKAGES := gtk+-3.0 libnm xkbcommon xkbregistry icu-uc
SOURCES := $(addprefix ui/,installer.c view.c picker.c region.c storage.c)
THEME := sumi-fuji
LOGO := ../shell/assets/logos/mountain-symbolic.svg
DEFAULT_FONT := $(shell awk '/^#define FUJI_DEFAULT_FONT / {print $$3}' ../shell/lib/font.h)
export THEME

.PHONY: all preview
all: $(OUT)/fuji-installer
preview: all
	"$(OUT)/fuji-installer"

# Re-evaluate the catalog even when switching back to a previously built theme.
.PHONY: FORCE
$(OUT)/resources.c: FORCE
	mkdir -p "$(OUT)"
	@set -eu; \
	accent=$$(awk '$$1 == ENVIRON["THEME"] && $$1 ~ /^[a-z0-9-]+$$/ {print $$2}' ../shell/themes/catalog); \
	echo "$$accent" | grep -Eq '^[[:xdigit:]]{6}$$' || { echo "Unknown installer theme: $$THEME" >&2; exit 1; }; \
	test -n '$(DEFAULT_FONT)'; \
	cp "../shell/themes/wallpapers/$$THEME.jpg" "$(OUT)/wallpaper.jpg"; \
	cp live/storage.py "$(OUT)/storage.py"; \
	sed "s/#8f8aac/#$$accent/g" $(LOGO) > "$(OUT)/mountain.svg"; \
	sed -e "s/@THEME_ACCENT@/#$$accent/g" -e 's/@DEFAULT_FONT@/$(DEFAULT_FONT)/g' ui/installer.css > "$(OUT)/installer.css"
	glib-compile-resources --generate-source --sourcedir="$(OUT)" --target="$(OUT)/resources.new.c" ui/resources.xml
	@cmp -s "$(OUT)/resources.new.c" "$@" || mv "$(OUT)/resources.new.c" "$@"
	@rm -f "$(OUT)/resources.new.c"

$(OUT)/fuji-installer: $(SOURCES) ui/installer.h $(OUT)/resources.c Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wall -Wextra $(SOURCES) "$(OUT)/resources.c" \
		$(LDFLAGS) $(shell pkg-config --cflags --libs $(PACKAGES)) -o "$@"

.DELETE_ON_ERROR:
