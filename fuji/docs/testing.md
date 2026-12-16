# What to run after a change

Run from the repository root. [Makefile](../../Makefile) defaults to `make check`.
Native verification outputs go to `~/.cache/fuji/checks/` by default.
Use `make -j4 check CHECK_DIR="$(mktemp -d)"` for a clean build.

| Change | Command | Coverage and requirements |
| --- | --- | --- |
| Navigation or moved files | `make check-docs` | [Local paths and heading fragments](../../tools/check-docs.py) in tracked and new non-ignored Markdown. Requires Git and Python 3. |
| Core defaults, desktop setup or artwork | `make check-fuji` | [Installer tests](../tests/test_desktop.py) use temporary homes and mocked commands. Includes mode switching, enabled units, catalog ↔ JPEG parity and GTK defaults. Native widget rendering can skip without a display or GTK development files. |
| Personal profiles, tools or services | `make check-workstation` | [Installer](../../workstation/tests/test_installer.py), [desktop](../../workstation/tests/test_desktop.py), [tools](../../workstation/tests/test_tools.py), [services](../../workstation/tests/test_services.py), [preview skill](../../workstation/tests/test_preview_skill.py) with [shared fixtures](../../workstation/tests/support.py) |
| Native code, headers, theme publication | `make check-shell` | Builds every [client](../shell/Makefile) with the [Arch build dependencies](../README.md#install-on-arch). [Theme test](../shell/tests/theme.sh) uses isolated state and mock Hyprland. |
| USB media helper | `make check-media` | [Simulated drives](../iso/tests/test_media.py) and temporary files. FAT32 test uses `dosfstools` if available. No physical devices or privileges required. |
| Existing user after a path move | `make check-links` | [Read-only scan](../../tools/check-links.py) of existing links pointing into this checkout or `/usr/share/fuji`. Reports dangling targets. Missing optional links are allowed. |
| Settings, panel lifecycle, portal | `make check-gui` | Includes shell checks, [panel reuse and teardown](../shell/tests/panels.py) and [portal requests](../shell/tests/portal.py) on private D-Bus sessions. Run inside a graphical session with Python GObject bindings and portal interfaces installed. |
| Installer interface or scripts | `make check-iso` | Bash syntax and GTK installer compilation. Then [preview](../iso/README.md#try-the-interface) at regular and compact sizes. No image is created. |
| Resources or installed paths | `make check-package PACKAGE=/path/to/fuji-desktop.pkg.tar.zst` | [Extracted package smoke test](../packaging/check) in a temporary home; see below. |

`make check` runs the first five rows. Use `python3 -m unittest discover -s
workstation/tests -p 'test_services.py' -v` to narrow a suite. For shared
[installer helpers](../installer/common.sh), run both Python suites.

## Debug a failed check

- **Unexpected recompilation:** run `make -n -C fuji/shell OUT="$HOME/.cache/fuji/checks/shell" -W panels/settings/settings.h all`.
  This simulates a header change. Only translation units that include that
  header and their binary should rebuild. Inspect `obj/panels/settings/*.d`.
- **Works in the checkout only:** compare `readlink -f ~/.config/fuji` with
  the [path contract](architecture.md#path-contract). Inspect `bsdtar -tf`
  on the package and check the [allowlist](../packaging/PKGBUILD).
- **Installed client shows old behavior:** check `fuji session status`,
  then `journalctl --user -b -u fuji-panels.service` with the relevant
  [unit name](../shell/README.md#client-index). A verification build is
  separate from `fuji build`. See [reload rules](development.md#which-changes-go-live).

## Package and VM

Build as an ordinary Arch user. The build fetches the pinned Mountain archive
unless it is cached. The check runs the extracted package's setup helpers
twice with login-shell changes disabled, switches desktop links to the checkout
and back between runs, checks legacy package targets, initializes the theme, generates
preview caches and compares runtime resources to this checkout.

```bash
out=$(mktemp -d)
./fuji/packaging/build "$out"
make check-package PACKAGE="$out/fuji-desktop.pkg.tar.zst"
```

Use the [packaged desktop VM](../lab/README.md#test-the-packaged-desktop)
for Pacman, offline setup, login and services. For boot, storage, installer or
first-login changes, [build a new ISO](../iso/README.md#build-the-image) and
run the [UEFI installation test](../lab/README.md#test-the-installation-medium).
The VM exercises the real disk backend on disposable drives. A preview stops
before installation and cannot validate disk writes or the installed system.
