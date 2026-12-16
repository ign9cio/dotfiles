# Verification

Run `make -j4 check CHECK_DIR="$(mktemp -d)"` from the root. This runs:

- `make check-installer`: [profile, service, link and desktop tests](../tests/)
  in temporary homes using mocked commands, plus lab CLI validation.
- `make check-shell`: build all [clients](../fuji/Makefile) using the
  [desktop dependencies](../installer/packages/fuji.txt) and run isolated theme tests.

For GTK changes run `make check-gui` on an isolated graphical session with
Python GObject bindings and the portal interfaces. It exercises panel reuse,
teardown and portal requests on private session buses. Native GTK rendering in
the installer suite can skip without a display or GTK development files.

For installation or login changes run the [VM lab](../lab/README.md#test-the-installer)
against both profiles. Check `./install --dry-run`, `./install --headless --dry-run`
and `./install --service all --dry-run` before provisioning a machine.

## Debug a failed check

- **Unexpected recompilation:** run `make -n -C fuji OUT="$HOME/.cache/fuji/checks/shell" -W panels/settings/settings.h all`.
  This simulates a header change. Only translation units that include that
  header and their binary should rebuild. Inspect `obj/panels/settings/*.d`.
- **Works in the checkout only:** compare `readlink -f ~/.local/share/fuji` with
  the [path contract](architecture.md#path-contract).
- **Installed client shows old behavior:** check `fuji session status`,
  then `journalctl --user -b -u fuji-panels.service` with the relevant
  [unit name](../fuji/README.md#client-index). A verification build is
  separate from `fuji build`. See [reload rules](development.md#which-changes-go-live).
