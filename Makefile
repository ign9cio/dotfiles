# Verification only. Run `fuji build` to update an installed development session.
CHECK_DIR ?= $(or $(XDG_CACHE_HOME),$(HOME)/.cache)/fuji/checks
PYTHON ?= python3

.PHONY: check check-fuji check-workstation check-shell check-gui check-package
check: check-fuji check-workstation check-shell

check-fuji:
	$(PYTHON) -m unittest discover -s fuji/tests

check-workstation:
	$(PYTHON) -m unittest discover -s workstation/tests

check-shell:
	$(MAKE) -s -C fuji/shell OUT="$(abspath $(CHECK_DIR))/shell" check

check-gui: check-shell
	$(MAKE) -s -C fuji/shell OUT="$(abspath $(CHECK_DIR))/shell" check-panels check-portal

check-package:
	bash fuji/packaging/check "$(PACKAGE)"
