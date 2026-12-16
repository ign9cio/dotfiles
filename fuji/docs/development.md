# Changing Fuji

[Task index](../../AGENTS.md) · [Runtime paths](architecture.md#path-contract) · [Checks](testing.md)

## Which changes go live?

| Edit | How to load it in development |
| --- | --- |
| C or headers | `fuji build`, then `fuji session restart SERVICE` using the [client index](../shell/README.md#client-index) |
| Shared native code | `Super+Ctrl+Shift+R` builds and restarts the shell on success. `Super+Shift+R` only restarts. Neither restarts the portal backend. |
| CSS, icons or images cached by a client | Restart that client. Panels own the Settings and monitor providers. For a new catalog row also reload Settings. |
| Theme selection or changed catalog values | `fuji select ID` or `fuji refresh`; see [theme authoring](themes.md) |
| Hyprland modules | Check `hyprctl configerrors` after reload. A compositor reload is different from a shell restart. |
| Linked user unit | `systemctl --user daemon-reload`, then restart the affected unit |
| New home link, package resource or dependency | Follow [shipping a file](#shipping-a-file); a native rebuild alone cannot install it |
| Live installer UI | `make -C fuji/iso preview`; that binary has its own embedded resources |

`make check-shell` uses a separate build tree. For an isolated single-client
compile, run `make -C fuji/shell OUT="$HOME/.cache/fuji/checks/shell" panels`.
Use the `all` or client targets for compilation. The `build` target also runs
initialization and reads the active user's linked configuration.

## Settings

All pages are in [panels/settings/](../shell/panels/settings/). The page ID
is the argument to `fuji settings PAGE`. The display name can differ.

| ID | Builder and related code |
| --- | --- |
| `overview` | [overview.c](../shell/panels/settings/overview.c) builds shared controls; radio, audio and power pages attach their data |
| `network` | [network.c](../shell/panels/settings/network.c): NetworkManager, Nearby, Saved, Interfaces |
| `bluetooth` | [bluetooth.c](../shell/panels/settings/bluetooth.c): BlueZ device list and pairing agent |
| `audio` | [audio.c](../shell/panels/settings/audio.c): Sound, PipeWire's PulseAudio interface and WirePlumber |
| `power` | [power.c](../shell/panels/settings/power.c): UPower and power profiles |
| `appearance` | [appearance.c](../shell/panels/settings/appearance.c): gallery and font picker; [preview.c](../shell/panels/settings/preview.c): miniature desktop; [assets.c](../shell/panels/settings/assets.c): cached images |
| `shell` | [shell.c](../shell/panels/settings/shell.c): visibility, clock, idle, clipboard, screenshots, overlays and notifications |
| `shortcuts` | [shortcuts.c](../shell/panels/settings/shortcuts.c): searchable reference, not binding registration |

### Add a page

1. Add `example.c` with `void example_page(GtkWidget *panel)`. Declare the
   builder and a `SettingsPage` enum member in [settings.h](../shell/panels/settings/settings.h).
   Keep the enum and `pages[]` in matching order. `NETWORK_PAGE` through
   `POWER_PAGE` are eagerly loaded for Overview; put unrelated pages outside
   that range. Overview and Shell exist before the initial theme callback.
2. In [settings.c](../shell/panels/settings/settings.c) register the stable ID,
   title, glyph, search keywords and builder in `pages[]`; add a designated
   `hints[]` entry. `load_page` supplies the title and status label.
   Use `panel_header` and helpers in [control.c](../shell/panels/control.c).
   Scope CSS under the page ID in [controls.css](../shell/panels/controls.css).
3. Add the stem to `SETTINGS` in the [shell Makefile](../shell/Makefile)
   and the ID to `run()`'s `pages[]` in [fuji.c](../shell/fuji.c). Add a
   direct command only if the page also needs a CLI alias.
4. Extend the page loop in [panels.py](../shell/tests/panels.py). Run
   `make check-gui`. Check search, Tab order, keyboard hints, repeated
   opening and Escape. Document user-visible behavior in [desktop.md](desktop.md).

### Add a preference

For an integer choice use `option()` in the Shell page. Each entry is
`value:label`, joined by `|`. Use the same stable key and default in
`preference()` at the consumer. For example `clock-format` goes from
`shell_page` to [bar-status.c](../shell/bar/bar-status.c); the preference
callback refreshes the clock. Only `idle` needs a service restart in `save()`.
Use [preferences.c](../shell/lib/preferences.c) for storage. Paths and font
families have their own formats; see [state and events](architecture.md#state-and-events).

### Change interface typography

Edit `fuji_fonts` in [font.c](../shell/lib/font.c), the default and scale
limits in [font.h](../shell/lib/font.h), and the [official font packages](../installer/packages.txt).
Keep scale validation in [interface-font](../config/scripts/interface-font)
consistent. The helper produces per-user GTK, Qt and Fontconfig copies only
for links Fuji owns. If changing the default, align GTK 3/4 `settings.ini`,
Qt `config.json`, `60-fuji.conf`, `apply_desktop_preferences`, the ISO
profile fonts and the [VM font assertion](../lab/desktop.py).

`fuji_load_css` and `fuji_face` in [ui.c](../shell/lib/ui.c) apply text
typography. Keep dedicated icon faces explicit. Check the two-column picker,
editable sample, preview vs applied check mark, Escape, reset, new login,
international text and largest size. Kitty and the ISO do not follow saved
desktop typography. The installer uses the build-time default family.

## Shortcuts and Hyprland

1. Choose the owner: [Core shortcuts](../config/hypr/modules/keybinds.lua),
   [personal apps](../../workstation/config/hypr/apps.lua), or local
   `~/.config/fuji-local/keybinds.lua`. [hyprland.lua](../config/hypr/hyprland.lua)
   applies them in that order. [settings.lua](../config/hypr/modules/settings.lua)
   supplies the modifier and app names. Check existing bindings with `hyprctl binds`.
2. A native action normally calls `~/.config/scripts/fuji COMMAND`. Extend
   `usage` and `run()` in [fuji.c](../shell/fuji.c) if needed. The action
   name, D-Bus owner and argument type must match the client's registration.
3. For a discoverable Core binding update [shortcuts.c](../shell/panels/settings/shortcuts.c)
   and [desktop.md](desktop.md). Test both the CLI and the key. Development-only
   entries should check for the shell Makefile in both the binding and the list.

Other modules: [input](../config/hypr/modules/input.lua), [monitors](../config/hypr/modules/monitors.lua),
[appearance](../config/hypr/modules/appearance.lua), [environment](../config/hypr/modules/env.lua),
[window rules and border accents](../config/hypr/modules/window-rules.lua),
[session hooks](../config/hypr/modules/autostart.lua). Kipp overrides belong
to [Workstation](../../workstation/docs/desktop.md).

## Add a panel or client

- For another transient window, follow [calendar.c](../shell/panels/calendar.c).
  Declare its builder in [panels.h](../shell/panels/panels.h), register it in
  [panels.c](../shell/panels/panels.c), add its stem to `PANELS`, and route
  the command through `run()` in the CLI. Test close/reopen in `panels.py`.
  Release subscriptions on destroy. Reserve retained windows for costly state.
- For an independent process, put a small client in [services/](../shell/services/)
  or give a multi-file client a feature directory. In the Makefile add its name
  to `CLIENTS`, define `NAME_SOURCES` (relative stems, no `.c`) and
  `NAME_PACKAGES` (pkg-config modules). `LIB` holds shared objects. Objects
  and `.d` files mirror source paths under `OUT/obj/`; executables stay flat.
- For a resident process add a [user unit](../config/systemd/user/), link it
  in `prepare_desktop`, and decide between [session startup](../config/systemd/user/hyprland-session.target)
  and [D-Bus activation](../shell/dbus/). Add the service to the appropriate
  restart list in `session()` and register the CLI route. Check the package,
  login ordering, service restart and session teardown.

## Shipping a file

| What is being added? | Where and how |
| --- | --- |
| Core runtime package | [installer/packages.txt](../installer/packages.txt), one official Arch package per line, no comments or blanks: `PKGBUILD` uses `mapfile` directly |
| Build tool only | `makedepends` in [PKGBUILD](../packaging/PKGBUILD), dev and package build prerequisites in [install](../install), and build-host instructions |
| Shell CSS, data, helper, unit, desktop default | [shell/](../shell/) or [config/](../config/); add runtime paths to the recipe's explicit `package()` list. Use executable mode for commands. |
| Per-user destination | `link_desktop_configs`, `prepare_desktop` or `link_default` in [desktop.sh](../installer/desktop.sh); test existing files and repeated setup in [test_desktop.py](../tests/test_desktop.py) |
| Live image only | [ISO profile](../iso/profile/packages.x86_64) and [image builder](../iso/build) |
| Personal or AUR dependency | [Workstation package rules](../../workstation/docs/development.md#add-a-tool) |

The [package builder](../packaging/build) copies `config`, `shell`, `installer`,
`install` and the recipe into a clean directory. Inputs cannot be symlinks.
The package includes only the files selected by `package()`. A file visible
from a development link can therefore be missing on a clean install.
Build and run the [archive check](testing.md#package-and-vm) before shipping.
