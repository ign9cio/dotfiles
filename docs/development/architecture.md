# Fuji architecture

[Client index](../../fuji/README.md#client-index) · [Development](fuji.md) · [Checks](testing.md)

Fuji runs as a set of native clients in a Hyprland session. The `fuji`
command routes actions to those clients over D-Bus. The user systemd
manager starts and stops them with the graphical session.

| Directory | Contents |
| --- | --- |
| [fuji/src](../../fuji/src/) | CLI, GTK clients and shared C code |
| [fuji/resources](../../fuji/resources/) | Stylesheets, fonts, icons, theme catalog and wallpapers |
| [fuji/integration](../../fuji/integration/) | Login registration, systemd units, D-Bus and portal definitions |
| [fuji/scripts](../../fuji/scripts/) | Standalone diagnostics |
| [fuji/hypr](../../fuji/hypr/) | Shell hooks, rules, Hyprpaper, Hyprlock and Hypridle |
| [config](../../config/) | Hyprland configuration, application defaults and service files |
| [installer](../../installer/) | [Profiles](../../installer/profiles/), package lists, setup modules and service activation |

## Path contract

| Destination | Source or purpose |
| --- | --- |
| `~/.local/bin/fuji` | Dispatcher in `~/.local/lib/fuji/` alongside its clients |
| `~/.local/bin/tailscale-routes`, `$XDG_CONFIG_HOME/tailscale/{routes.conf,hosts}` | [Route CLI](../../bin/tailscale-routes) and [declarations](../../config/tailscale/) linked by both profiles. `local.conf` stays on the machine. |
| `$XDG_DATA_HOME/fuji` (default `~/.local/share/fuji`) | [Fuji](../../fuji) resources and Makefile, linked to the checkout |
| `~/.cache/fuji/build` | Object files and staging binaries; `fuji build` publishes clients and primes previews |
| `~/.config/hypr`, `~/.config/kitty` | Application directories under [config](../../config) |
| `~/.config/systemd/user` | [Fuji units and Hyprpaper drop-in](../../fuji/integration/systemd) plus [profile service files](../../config/systemd/user) |
| `~/.local/share/dbus-1/services` | [D-Bus descriptors](../../fuji/integration/dbus) for systemd activation |
| `~/.local/share/xdg-desktop-portal/portals` | [Fuji portal](../../fuji/integration/portal/fuji.portal); broker routing in `~/.config/xdg-desktop-portal` |
| `~/.local/share/themes/Mountain`, `icons/Mountain` | [Pinned GTK and icon files](../../installer/resources/mountain/source.sh) cached under `dotfiles/mountain/` in the data directory |

Run `python3 fuji/scripts/doctor` to check the linked checkout, theme assets,
fonts and active services. If you move the checkout, rerun `./install` from
its new location before signing back into Fuji.

## From login to a Settings page

1. The greeter runs [start-fuji](../../fuji/integration/session/start-fuji) via
   `/usr/share/wayland-sessions/fuji.desktop`. This machine-wide entry calls
   `/usr/local/bin/start-fuji`, which selects the user's [Fuji config](../../fuji/hypr/hyprland.lua).
   The launcher sets `XDG_CURRENT_DESKTOP=Fuji:Hyprland` for desktop identity
   and portal routing. Only the Fuji config suppresses Hyprland's warning
   about this intentional value.
   See [Fuji → User → Host → Local](hyprland.md) for both login paths.
   The stock Hyprland login is a best-effort fallback. [Optional cleanup](configuration.md)
   removes the stock login entries.
2. [autostart.lua](../../fuji/hypr/autostart.lua) calls `fuji session start`.
   `session()` in [main.c](../../fuji/src/main.c) publishes the display environment
   to D-Bus/systemd and starts [fuji-session.target](../../fuji/integration/systemd/fuji-session.target).
3. [fuji-build.service](../../fuji/integration/systemd/fuji-build.service) runs `fuji build`
   to update clients and prime previews.
   [Hyprpaper's drop-in](../../fuji/integration/systemd/hyprpaper.service.d/fuji.conf)
   calls `fuji refresh` once wallpaper IPC is ready. Fuji units require the launcher’s
   session marker and stop with `fuji-session.target`.
4. Example: `Super+Shift+T` → [keybinds.lua](../../fuji/hypr/keybinds.lua)
   → `fuji settings appearance` → `run()` and `action()` in the CLI →
   `local.fuji.Panels` action `open` → [open_panel](../../fuji/src/panels/panels.c)
   → [settings_open, select_page, load_page](../../fuji/src/panels/settings/settings.c)
   → [appearance_page](../../fuji/src/panels/settings/appearance.c).
5. `fuji session restart fuji-panels` replaces that one resident process.
   A compositor reload re-reads Lua and triggers theme refresh; it does not
   compile or replace native executables.

## State and events

| Location | Writer → reader | Lifetime |
| --- | --- | --- |
| `~/.local/state/fuji/selection` | [catalog.c](../../fuji/src/lib/catalog.c) saves an ID; `fuji_selected` falls back to `sumi-fuji` | Persistent |
| `~/.cache/fuji/active.theme` | `fuji_theme_init` / `fuji_apply_theme` → [theme.c](../../fuji/src/lib/theme.c) file monitors | Derived snapshot; regenerate with `fuji refresh` |
| `~/.local/state/fuji/font`, `toolkits/` | [font.c](../../fuji/src/lib/font.c) → shell subscribers, GSettings and Fontconfig | Persistent; Inter at 100% by default |
| `~/.local/state/fuji/shell.ini` | [Shell page](../../fuji/src/panels/settings/shell.c) → [preferences.c](../../fuji/src/lib/preferences.c) and each consumer | Integer keys under `[Shell]` |
| `~/.local/state/fuji/screenshots` | Shell page's portal folder selection → [screenshot](../../fuji/src/cli/screenshot.c) | Absolute directory, defaults to `~/screenshots` |
| `~/.cache/fuji/*.rgb` | [assets.c](../../fuji/src/panels/settings/assets.c) caches crops, landscape and thumbnails | Derived from wallpaper identity and dimensions |
| `$XDG_RUNTIME_DIR/fuji-modes/` | [fuji-modes.service](../../fuji/integration/systemd/fuji-modes.service), bar and notifications | Stay Awake / Do Not Disturb, session only |
| `~/.cache/fuji/hyprlock.conf`, `$XDG_RUNTIME_DIR/fuji-idle.conf` | [CLI](../../fuji/src/main.c) combines [templates](../../fuji/hypr) and current preferences | Regenerated; edit templates instead |

`fuji_watch_theme` synchronously delivers the first theme and watches the
snapshot and font state. Strings in a delivered `FujiTheme` are borrowed;
copy data retained beyond the callback. `watch_preferences` has one callback
per process; extend the existing consumer. Use the owning service's event
source rather than a timer to discover changes.
