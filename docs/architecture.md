# Fuji architecture

[Client index](../fuji/README.md#client-index) · [Development](development.md) · [Checks](testing.md)

[install](../install) selects a profile and optional services. Full setup calls
[desktop.sh](../installer/lib/desktop.sh) for the native desktop and
[setup.sh](../installer/lib/setup.sh) for terminal tools and applications.
The headless profile needs neither a display nor a desktop build.

## Path contract

| Destination | Source or purpose |
| --- | --- |
| `~/.local/bin/fuji` | Dispatcher in `~/.local/lib/fuji/` alongside its clients |
| `$XDG_DATA_HOME/fuji` (default `~/.local/share/fuji`) | [Fuji](../fuji/) resources and Makefile, linked to the checkout |
| `~/.cache/fuji/build` | Object files and staging binaries; `fuji build` publishes clients and primes previews |
| `~/.config/hypr`, `kitty`, `scripts` | Application directories under [config](../config/) |
| `~/.config/systemd/user` | [Individual units](../config/systemd/user/) and Hyprpaper drop-in |
| `~/.local/share/dbus-1/services` | [D-Bus descriptors](../fuji/dbus/) for systemd activation |
| `~/.local/share/xdg-desktop-portal/portals` | [Fuji portal](../fuji/portal/fuji.portal); broker routing in `~/.config/xdg-desktop-portal` |
| `~/.local/share/themes/Mountain`, `icons/Mountain` | [Pinned GTK and icon files](../config/mountain/source.sh) cached under `dotfiles/mountain/` in the data directory |

### Migrating an existing checkout

Log out to a TTY before updating a linked desktop. If you use a local
`workstation/config/nvim/lazy-lock.json`, move it to `config/nvim/` after
updating, keeping a backup if both exist. Run `./install` from the
updated checkout as your normal user, then reboot. The installer retargets
managed links, including directly enabled user units. Keep your saved state
and `~/.config/fuji-local` overrides. Old system packages are not uninstalled.
Use `python3 fuji/tools/doctor` to inspect paths and active services.

## From login to a Settings page

1. Ly launches Hyprland. [hyprland.lua](../config/hypr/hyprland.lua) loads
   Core modules, then optional personal and machine overrides.
2. [autostart.lua](../config/hypr/modules/autostart.lua) calls `fuji session start`.
   `session()` in [fuji.c](../fuji/fuji.c) publishes the display environment
   to D-Bus/systemd and starts [hyprland-session.target](../config/systemd/user/hyprland-session.target).
3. [fuji-build.service](../config/systemd/user/fuji-build.service) runs `fuji build`
   to update clients and prime previews.
   [Hyprpaper's drop-in](../config/systemd/user/hyprpaper.service.d/fuji.conf)
   calls `fuji refresh` once wallpaper IPC is ready. The bar is enabled on
   `graphical-session.target` separately from the target's `Wants=`.
4. Example: `Super+Shift+T` → [keybinds.lua](../config/hypr/modules/keybinds.lua)
   → `fuji settings appearance` → `run()` and `action()` in the CLI →
   `local.fuji.Panels` action `open` → [open_panel](../fuji/panels/panels.c)
   → [settings_open, select_page, load_page](../fuji/panels/settings/settings.c)
   → [appearance_page](../fuji/panels/settings/appearance.c).
5. `fuji session restart fuji-panels` replaces that one resident process.
   A compositor reload re-reads Lua and triggers theme refresh; it does not
   compile or replace native executables.

## State and events

| Location | Writer → reader | Lifetime |
| --- | --- | --- |
| `~/.local/state/fuji/selection` | [catalog.c](../fuji/lib/catalog.c) saves an ID; `fuji_selected` falls back to `sumi-fuji` | Persistent |
| `~/.cache/fuji/active.theme` | `fuji_theme_init` / `fuji_apply_theme` → [theme.c](../fuji/lib/theme.c) file monitors | Derived snapshot; regenerate with `fuji refresh` |
| `~/.local/state/fuji/font`, `toolkits/` | [font.c](../fuji/lib/font.c) and [interface-font](../config/scripts/interface-font) → shell subscribers, GTK, Qt and Fontconfig | Persistent; Inter at 100% by default |
| `~/.local/state/fuji/shell.ini` | [Shell page](../fuji/panels/settings/shell.c) → [preferences.c](../fuji/lib/preferences.c) and each consumer | Integer keys under `[Shell]` |
| `~/.local/state/fuji/screenshots` | Shell page's portal folder selection → [screenshot](../config/scripts/screenshot) | Absolute directory, defaults to `~/screenshots` |
| `~/.cache/fuji/*.rgb` | [assets.c](../fuji/panels/settings/assets.c) caches crops, landscape and thumbnails | Derived from wallpaper identity and dimensions |
| `$XDG_RUNTIME_DIR/fuji-modes/` | [fuji-modes.service](../config/systemd/user/fuji-modes.service), bar and notifications | Stay Awake / Do Not Disturb, session only |
| `~/.cache/fuji/hyprlock.conf`, `$XDG_RUNTIME_DIR/fuji-idle.conf` | [CLI](../fuji/fuji.c) combines [templates](../fuji/session/) and current preferences | Regenerated; edit templates instead |

`fuji_watch_theme` synchronously delivers the first theme and watches the
snapshot and font state. Strings in a delivered `FujiTheme` are borrowed;
copy data retained beyond the callback. `watch_preferences` has one callback
per process; extend the existing consumer. Use the owning service's event
source rather than a timer to discover changes.
