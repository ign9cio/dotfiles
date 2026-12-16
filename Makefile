# Verification only. Run `fuji build` to update an installed development session.
CHECK_DIR ?= $(or $(XDG_CACHE_HOME),$(HOME)/.cache)/fuji/checks
PYTHON ?= python3

.PHONY: check check-installer check-shell check-gui
check: check-installer check-shell

check-installer:
	$(PYTHON) -B -m unittest discover -s tests
	$(PYTHON) -B lab/check-base.py --help >/dev/null

check-shell:
	$(MAKE) -s -C fuji OUT="$(abspath $(CHECK_DIR))/shell" check

check-gui: check-shell
	$(MAKE) -s -C fuji OUT="$(abspath $(CHECK_DIR))/shell" check-panels check-portal
