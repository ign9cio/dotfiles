# How Fuji fits together

[Task index](../../AGENTS.md) · [Client index](../shell/README.md#client-index) · [Change recipes](development.md) · [Tests](testing.md)

Fuji supplies the desktop and a minimal terminal. [Workstation](../../workstation/README.md)
adds personal tools through optional hooks. The desktop starts and runs with
only the files under `fuji/`. A new user does not need the source checkout.

## Three ways into the same desktop

| Starting point | Execution path | Installed result |
| --- | --- | --- |
| Existing Arch, `./fuji/install` | [install](../install) → [build](../packaging/build) → [PKGBUILD](../packaging/PKGBUILD) → `pacman -U` → `prepare_desktop` | Pacman owns the binaries and defaults; per-user links point into `/usr/share/fuji/` |
| Existing Arch, `./fuji/install --dev` | Same entry → dependencies and compiler → `prepare_desktop` → `make build` | Links into the checkout; executables in the user's cache |
| Blank UEFI disk | [ISO build](../iso/build) → [live login](../iso/live/live.bash) → GUI or text → [install-system](../iso/live/install-system) | Installs the same Pacman package, runs `fuji-setup` as the new user and prepares first boot |

`fuji-setup` is the installed [install script](../install). Its resolved path
selects the packaged branch, which skips package installation and compilation.
`--activate` applies preferences and enables services. The ISO has no running
target user manager, so the backend uses a private bus for preferences and
creates the bar enablement link directly.

**Why there are two installer directories:** [installer/](../installer/)
prepares a user and their links on an existing system. [iso/](../iso/README.md#file-map)
boots a live environment and installs the OS. The [lab](../lab/README.md)
drives both flows in disposable guests; none of its code ships.

## Path contract

For a read-only session summary, run `./fuji/tools/doctor` as the desktop
user. The [inspector](../tools/doctor) checks linked assets, cached theme,
font resolution, unit state and running executable identity without invoking
the shell bootstrap. A different inode can simply mean a recent rebuild.

`~/.config`, `~/.cache`, `~/.local/share` and `~/.local/state` below are
the default XDG locations. Desktop startup and Hyprland bindings expect the
standard home layout. Check `readlink -f ~/.config/fuji` before diagnosing
edits that do not appear on screen.

| Consumer | Development source | Package / installed path |
| --- | --- | --- |
| `~/.config/fuji` | [shell/](../shell/) including source and Makefile | `/usr/share/fuji/shell/` runtime files only |
| `~/.config/scripts/fuji` | [bootstrap](../config/scripts/fuji) → `~/.cache/fuji/build/fuji` | `/usr/bin/fuji` → `/usr/lib/fuji/fuji` |
| `client()` in [fuji.c](../shell/fuji.c) | Sibling executables in `~/.cache/fuji/build/` | Sibling executables in `/usr/lib/fuji/` |
| `~/.config/hypr`, `kitty`, `scripts` | Whole directories in [config/](../config/) | `/usr/share/fuji/config/` subdirectories |
| `~/.config/systemd/user` | [User units](../config/systemd/user/) and Hyprpaper drop-in | Individual links; package adapts build and battery commands |
| `~/.local/share/dbus-1/services` | [D-Bus activation descriptors](../shell/dbus/) | Individual links into `shell/dbus/`; these tell the bus which systemd unit owns a name |
| Portal broker | [Descriptor](../shell/portal/fuji.portal) and [routing](../shell/portal/hyprland-portals.conf) | `~/.local/share/xdg-desktop-portal/portals/` and `~/.config/xdg-desktop-portal/` |
| GTK, Qt, Fontconfig, status glyphs | [User links](../installer/desktop.sh) in `link_desktop_configs` | Individual links to defaults; custom typography uses per-user copies |
| Mountain GTK / icon ports | [Pinned archive](../config/mountain/source.sh) → `~/.local/share/dotfiles/mountain/<revision>/` | `/usr/share/fuji/mountain/`; both modes link the same theme names under `~/.local/share/` |

`create_symlink` in [common.sh](../installer/common.sh) backs up conflicting
regular paths before replacement. `link_default` preserves an existing
personal prompt and Zsh setup. `link_user_unit` also updates recognized
enablement links. An edit to a linked file is visible on disk immediately;
a running program may still have the old data loaded.

### Moving an existing checkout to this layout

On a development machine run `make check-links` to locate stale links.
Use `./fuji/install --dev --dry-run` to inspect the
plan, then `./fuji/install --dev` to relink the three activation descriptors,
portal descriptor and policy, and status font, and build the new clients.
Reload affected services or start a fresh session. The package ships
compatibility links for the six former per-user targets. Re-running
`fuji-setup` points directly at their new locations.

## From login to a Settings page

1. Ly launches Hyprland. [hyprland.lua](../config/hypr/hyprland.lua) loads
   Core modules, then optional personal and machine overrides.
2. [autostart.lua](../config/hypr/modules/autostart.lua) calls `fuji session start`.
   `session()` in [fuji.c](../shell/fuji.c) publishes the display environment
   to D-Bus/systemd and starts [hyprland-session.target](../config/systemd/user/hyprland-session.target).
3. [fuji-build.service](../config/systemd/user/fuji-build.service) builds in
   development; the package runs `fuji init` and `panels --cache` instead.
   [Hyprpaper's drop-in](../config/systemd/user/hyprpaper.service.d/fuji.conf)
   calls `fuji refresh` once wallpaper IPC is ready. The bar is enabled on
   `graphical-session.target` separately from the target's `Wants=`.
4. Example: `Super+Shift+T` → [keybinds.lua](../config/hypr/modules/keybinds.lua)
   → `fuji settings appearance` → `run()` and `action()` in the CLI →
   `local.fuji.Panels` action `open` → [open_panel](../shell/panels/panels.c)
   → [settings_open, select_page, load_page](../shell/panels/settings/settings.c)
   → [appearance_page](../shell/panels/settings/appearance.c).
5. `fuji session restart fuji-panels` replaces that one resident process.
   A compositor reload re-reads Lua and triggers theme refresh; it does not
   compile or replace native executables.

## State and events

| Location | Writer → reader | Lifetime |
| --- | --- | --- |
| `~/.local/state/fuji/selection` | [catalog.c](../shell/lib/catalog.c) saves an ID; `fuji_selected` falls back to `first-light` | Persistent |
| `~/.cache/fuji/active.theme` | `fuji_theme_init` / `fuji_apply_theme` → [theme.c](../shell/lib/theme.c) file monitors | Derived snapshot; regenerate with `fuji refresh` |
| `~/.local/state/fuji/font`, `toolkits/` | [font.c](../shell/lib/font.c) and [interface-font](../config/scripts/interface-font) → shell subscribers, GTK, Qt and Fontconfig | Persistent; Inter at 100% by default |
| `~/.local/state/fuji/shell.ini` | [Shell page](../shell/panels/settings/shell.c) → [preferences.c](../shell/lib/preferences.c) and each consumer | Integer keys under `[Shell]` |
| `~/.local/state/fuji/screenshots` | Shell page's portal folder selection → [screenshot](../config/scripts/screenshot) | Absolute directory, defaults to `~/screenshots` |
| `~/.cache/fuji/*.rgb` | [assets.c](../shell/panels/settings/assets.c) caches crops, landscape and thumbnails | Derived from wallpaper identity and dimensions |
| `$XDG_RUNTIME_DIR/fuji-modes/` | [fuji-modes.service](../config/systemd/user/fuji-modes.service), bar and notifications | Stay Awake / Do Not Disturb, session only |
| `~/.cache/fuji/hyprlock.conf`, `$XDG_RUNTIME_DIR/fuji-idle.conf` | [CLI](../shell/fuji.c) combines [templates](../shell/session/) and current preferences | Regenerated; edit templates instead |

`fuji_watch_theme` synchronously delivers the first theme and watches the
snapshot and font state. Strings in a delivered `FujiTheme` are borrowed;
copy data retained beyond the callback. `watch_preferences` has one callback
per process; extend the existing consumer. Use the owning service's event
source rather than a timer to discover changes.
