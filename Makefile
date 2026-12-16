# Verification only. Run `fuji build` to update an installed development session.
CHECK_DIR ?= $(or $(XDG_CACHE_HOME),$(HOME)/.cache)/fuji/checks
PYTHON ?= python3

.PHONY: check check-docs check-links check-fuji check-workstation check-shell check-gui check-iso check-media check-package
check: check-docs check-fuji check-workstation check-shell check-media

check-docs:
	$(PYTHON) tools/check-docs.py

# Explicit opt-in: inspect this user's installed links, not the test fixtures.
check-links:
	$(PYTHON) tools/check-links.py

check-fuji:
	$(PYTHON) -m unittest discover -s fuji/tests

check-workstation:
	$(PYTHON) -m unittest discover -s workstation/tests

check-shell:
	$(MAKE) -s -C fuji/shell OUT="$(abspath $(CHECK_DIR))/shell" check

check-gui: check-shell
	$(MAKE) -s -C fuji/shell OUT="$(abspath $(CHECK_DIR))/shell" check-panels check-portal

check-media:
	$(PYTHON) -B -m unittest discover -s fuji/iso/tests

check-iso: check-media
	bash -n fuji/iso/build
	bash -n fuji/iso/live/live.bash
	bash -n fuji/iso/live/install-system
	bash -n fuji/iso/live/fuji-install-text
	$(MAKE) -s -C fuji/iso OUT="$(abspath $(CHECK_DIR))/iso" all

check-package:
	bash fuji/packaging/check "$(PACKAGE)"
