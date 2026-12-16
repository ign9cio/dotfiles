# Changing Fuji

[Task index](../../AGENTS.md) · [Runtime paths](architecture.md#path-contract) · [Checks](testing.md)

## Which changes go live?

| Edit | How to load it |
| --- | --- |
| C or headers | `fuji build`, then `fuji session restart SERVICE` using the [client index](../../fuji/README.md#client-index) |
| Shared native code | `Super+Ctrl+Shift+R` builds first; `Super+Shift+R` uses existing binaries. Both run `hyprctl reload` before restarting shell services. Neither restarts the portal backend. |
| CSS, icons or images cached by a client | Restart that client. Panels own the Settings and monitor providers. For a new catalog row also reload Settings. |
| Theme selection or changed catalog values | `fuji select ID` or `fuji refresh`; see [theme authoring](themes.md) |
| Hyprland modules | Check `hyprctl configerrors` after reload. A compositor reload is different from a shell restart. |
| Linked user unit | `systemctl --user daemon-reload`, then restart the affected unit |
| New link or dependency | Update the [installer](#shipping-a-file) and rerun `./install` |

`make -C fuji OUT="$(mktemp -d)" check` uses a separate build tree. For an isolated single-client
compile, run `make -C fuji OUT="$HOME/.cache/fuji/checks/shell" panels`.
Use the `all` or client targets for compilation. The `build` target also runs
initialization and reads the active user's linked configuration.

## Settings

All pages are in [fuji/src/panels/settings/](../../fuji/src/panels/settings). The page ID
is the argument to `fuji settings PAGE`. The display name can differ.

| ID | Builder and related code |
| --- | --- |
| `overview` | [overview.c](../../fuji/src/panels/settings/overview.c) builds shared controls; radio, audio and power pages attach their data |
| `network` | [network.c](../../fuji/src/panels/settings/network.c): NetworkManager, Nearby, Saved, Interfaces |
| `bluetooth` | [bluetooth.c](../../fuji/src/panels/settings/bluetooth.c): BlueZ device list and pairing agent |
| `audio` | [audio.c](../../fuji/src/panels/settings/audio.c): Sound, PipeWire's PulseAudio interface and WirePlumber |
| `power` | [power.c](../../fuji/src/panels/settings/power.c): UPower and power profiles |
| `appearance` | [appearance.c](../../fuji/src/panels/settings/appearance.c): gallery and font picker; [preview.c](../../fuji/src/panels/settings/preview.c): miniature desktop; [assets.c](../../fuji/src/panels/settings/assets.c): cached images |
| `shell` | [shell.c](../../fuji/src/panels/settings/shell.c): visibility, clock, idle, clipboard, screenshots, overlays and notifications |
| `shortcuts` | [shortcuts.c](../../fuji/src/panels/settings/shortcuts.c): searchable reference, not binding registration |

### Add a page

1. Add `example.c` with `void example_page(GtkWidget *panel)`. Declare the
   builder and a `SettingsPage` enum member in [settings.h](../../fuji/src/panels/settings/settings.h).
   Keep the enum and `pages[]` in matching order. `NETWORK_PAGE` through
   `POWER_PAGE` are eagerly loaded for Overview; put unrelated pages outside
   that range. Overview and Shell exist before the initial theme callback.
2. In [settings.c](../../fuji/src/panels/settings/settings.c) register the stable ID,
   title, glyph, search keywords and builder in `pages[]`; add a designated
   `hints[]` entry. `load_page` supplies the title and status label.
   Use `panel_header` and helpers in [control.c](../../fuji/src/panels/control.c).
   Scope CSS under the page ID in [controls.css](../../fuji/resources/styles/controls.css).
3. Add the stem to `SETTINGS` in the [shell Makefile](../../fuji/Makefile)
   and the ID to `run()`'s `pages[]` in [main.c](../../fuji/src/main.c). Add a
   direct command only if the page also needs a CLI alias.
4. Extend the page loop in [panels.py](../../fuji/tests/panels.py). Run
   `make -C fuji OUT="$(mktemp -d)" check-panels check-portal`. Check search, Tab order, keyboard hints, repeated
   opening and Escape. Document user-visible behavior in the [desktop guide](../desktop/overview.md).

### Add a preference

For an integer choice use `option()` in the Shell page. Each entry is
`value:label`, joined by `|`. Use the same stable key and default in
`preference()` at the consumer. For example `clock-format` goes from
`shell_page` to [bar-status.c](../../fuji/src/bar/bar-status.c); the preference
callback refreshes the clock. Only `idle` needs a service restart in `save()`.
Use [preferences.c](../../fuji/src/lib/preferences.c) for storage. Paths and font
families have their own formats; see [state and events](architecture.md#state-and-events).

### Change interface typography

Edit `fuji_fonts` in [font.c](../../fuji/src/lib/font.c), the default and scale
limits in [font.h](../../fuji/src/lib/font.h), and the [official font packages](../../installer/packages/fuji.txt).
The native font publisher updates GSettings and managed Fontconfig links.
If changing the default, align `60-fuji.conf`, `apply_desktop_preferences`, and the
[VM font assertion](../../installer/lab/checks/installation.py).

`fuji_load_css` and `fuji_face` in [ui.c](../../fuji/src/lib/ui.c) apply text
typography. Keep dedicated icon faces explicit. Check the two-column picker,
editable sample, preview vs applied check mark, Escape, reset, new login,
international text and largest size. Kitty uses its own fixed-width font.

## Shortcuts and Hyprland

1. Choose the owner: [desktop shortcuts](../../fuji/hypr/keybinds.lua),
   [application shortcuts](../../config/hypr/keybinds.lua), or local
   `~/.config/fuji-local/keybinds.lua`. [Fuji’s entry point](../../fuji/hypr/hyprland.lua)
   applies them in that order. [applications.lua](../../config/hypr/applications.lua)
   supplies the modifier and app names. Check existing bindings with `hyprctl binds`.
2. A native action normally calls `~/.local/bin/fuji COMMAND`. Extend
   `usage` and `run()` in [main.c](../../fuji/src/main.c) if needed. The action
   name, D-Bus owner and argument type must match the client's registration.
3. Update the [Settings reference](../../fuji/src/panels/settings/shortcuts.c)
   and [shortcut guide](../desktop/shortcuts.md). Test the command and the key.
   The rebuild shortcut is available when `~/.local/share/fuji/Makefile` exists.

Other modules: [input](../../config/hypr/input.lua), [monitors](../../config/hypr/monitors.lua),
[appearance](../../config/hypr/appearance.lua), [environment](../../config/hypr/environment.lua),
[Fuji window rules](../../fuji/hypr/window-rules.lua),
[session hooks](../../fuji/hypr/autostart.lua). Keep [Kipp overrides](../../config/hypr/hosts/kipp/)
behind the hostname check in `config/hypr/hyprland.lua`. A host's `init.lua`
receives `local dir, layer = ...`. Use [layer.bind and layer.window_rule](../../config/hypr/layers.lua)
with the same chord string or rule name to replace an earlier definition.

## Add a panel or client

- For another transient window, follow [calendar.c](../../fuji/src/panels/calendar.c).
  Declare its builder in [panels.h](../../fuji/src/panels/panels.h), register it in
  [panels.c](../../fuji/src/panels/panels.c), add its stem to `PANELS`, and route
  the command through `run()` in the CLI. Test close/reopen in `panels.py`.
  Release subscriptions on destroy. Reserve retained windows for costly state.
- For an independent process, put a small client in [services/](../../fuji/src/services)
  or give a multi-file client a feature directory. In the Makefile add its name
  to `CLIENTS`, define `NAME_SOURCES` (relative stems, no `.c`) and
  `NAME_PACKAGES` (pkg-config modules). `LIB` holds shared objects. Objects
  and `.d` files mirror source paths under `OUT/obj/src/`; executables stay flat.
- For a resident process add a [user unit](../../fuji/integration/systemd), link it
  in `install_session`, and decide between [session startup](../../fuji/integration/systemd/fuji-session.target)
  and [D-Bus activation](../../fuji/integration/dbus). Add the service to the appropriate
  restart list in `session()` and register the CLI route. Check the build,
  login ordering, service restart and session teardown.

## Shipping a file

Add Fuji dependencies to [fuji.txt](../../installer/packages/fuji.txt) and
desktop packages to [applications.txt](../../installer/packages/applications.txt).
Register native clients in the [Makefile](../../fuji/Makefile). Files under
[resources](../../fuji/resources/) are available through the linked Fuji directory.
Link app defaults in [applications.sh](../../installer/modules/applications.sh)
and D-Bus descriptors, portal files and units in [session.sh](../../installer/modules/session.sh). Test fresh setup and reruns in
temporary homes, then use the [VM lab](../../installer/lab/README.md).
