OUT ?= $(or $(XDG_CACHE_HOME),$(HOME)/.cache)/fuji/iso
CFLAGS ?= -O2
PACKAGES := gtk+-3.0 libnm xkbcommon xkbregistry icu-uc
SOURCES := installer.c view.c picker.c region.c
ART := ../shell/views/first-light.jpg ../shell/styles/fuji/mountain-symbolic.svg

.PHONY: all preview
all: $(OUT)/fuji-installer
preview: all
	"$(OUT)/fuji-installer"

$(OUT)/resources.c: resources.xml installer.css $(ART)
	mkdir -p "$(OUT)"
	glib-compile-resources --generate-source --sourcedir=. --sourcedir=../shell --target="$@" $<

$(OUT)/fuji-installer: $(SOURCES) installer.h $(OUT)/resources.c Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wall -Wextra $(SOURCES) "$(OUT)/resources.c" \
		$(LDFLAGS) $(shell pkg-config --cflags --libs $(PACKAGES)) -o "$@"

.DELETE_ON_ERROR:
