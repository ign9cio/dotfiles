# Fuji Shell

[Architecture](../docs/architecture.md) · [Change recipes](../docs/development.md) · [Themes](../docs/themes.md) · [Checks](../docs/testing.md)

## Client index

Each row names a binary under `~/.cache/fuji/build/` in development or
`/usr/lib/fuji/` in the package. Follow a row rather than searching for the
name shown in the UI. Unit files live in [config/systemd/user](../config/systemd/user/).

| Binary | Where to change behavior | Owner or entry |
| --- | --- | --- |
| `fuji` | [CLI parsing, action routing, lock, idle, weather](fuji.c) | `~/.local/bin/fuji` |
| `panels` | [Window registry](panels/panels.c), [Settings](panels/settings/settings.c), [shared controls](panels/control.c), [CSS](panels/controls.css) | `fuji-panels` |
| `bar` | [Outputs and layout](bar/bar.c), [workspaces](bar/bar-workspaces.c), [devices, modes and clock](bar/bar-status.c), [tray](bar/bar-tray.c) | `fuji-bar` |
| `notifications` | [Toast queue, center, DND](notifications/notifications.c), [D-Bus API](notifications/notifications.xml), [style](notifications/notifications.css) | `fuji-notifications` |
| `clipboard` | [Picker](clipboard/clipboard.c), [Wayland offers](clipboard/clip-watch.c), [previews](clipboard/clip-preview.c) | `fuji-clipboard` |
| `launcher` | [Application discovery and search](services/launcher.c), [style](services/launcher.css) | `fuji-launcher` |
| `osd` | [Cairo artwork, meter and animation](services/osd.c), [level input](../config/scripts/level) | `fuji-osd` |
| `auth` | [Polkit agent](services/auth.c), [style](services/auth.css) | `fuji-auth` |
| `battery` | [UPower thresholds](services/battery.c), [notification messages](lib/events.c) | `fuji-battery` |
| `xdg-desktop-portal-fuji` | [Request dispatch](portal/xdg-desktop-portal-fuji.c), [files](portal/portal-files.c), [print](portal/portal-print.c), [other dialogs](portal/portal-dialogs.c), [style](portal/portal.css) | `xdg-desktop-portal-fuji` |

Within `panels`, [calendar](panels/calendar.c), [media](panels/media.c),
[session menu](panels/session.c), [monitor](panels/monitor.c) and [region selection](panels/region.c)
are separate from [Settings pages](../docs/development.md#settings).
The display name **Observatory** refers to `monitor`. Locking and idling use
[Hyprlock](session/hyprlock.conf) and [Hypridle](session/hypridle.conf) templates.

## Native clients

The package installs `fuji` in `/usr/bin`. Run `fuji help` for
commands or `fuji session status` for individual services. The [compiled
CLI](fuji.c) uses D-Bus for resident clients and executes other clients
directly. In [development mode](../README.md#development), the linked
[bootstrap](../config/scripts/fuji) recovers a missing build cache.

In development mode Make builds the CLI and clients into `$XDG_CACHE_HOME/fuji/build` at install
and login. It also prepares any missing or outdated theme previews so the
picker can open without decoding the wallpapers. Run `fuji build` after source
edits, then `fuji session restart SERVICE` for any changed resident service.
`make -C fuji/shell check` runs a build and an isolated theme integration test.
Use `make -C fuji/shell check-panels` in a graphical session to exercise
window reuse and teardown on a private D-Bus session.

The CLI and Settings use [lib/catalog.c](lib/catalog.c) for the catalog,
saved selection and atomic `active.theme` snapshot in the cache. `lib/theme.c`
reads it once, then watches for changes while a client is open. No polling
or background theme process is needed. Open a monitor and select a theme with a different
accent to see the graphs change without resetting history. After editing the
catalog, run `fuji refresh` to apply it to open clients.

`lib/ui.c` provides the shared GTK window, panel, labels, Escape handling and
base stylesheet. The OSD draws its own layer surface with Cairo and uses `fuji_face()` for text.

The [system panels](../docs/desktop.md#system-controls) share a GTK runtime
in [panels/](panels/panels.c). `fuji-panels.service` owns `local.fuji.Panels`.
Settings stays ready; Monitor retains its window after first use and stops
sampling when hidden. Calendar, Media and Session release their windows on
close. Region selection forwards the result to the calling screenshot script.
Restart this runtime with `fuji session restart fuji-panels`.

`bar/`, `notifications/`, `clipboard/` and `portal/` each contain an independent
client and its resources. Smaller clients live in `services/`. `services/battery.c` runs
without GTK and watches UPower's aggregate display device. `lib/events.c`
defines the notification text, urgency and replacement tags for battery and
radio changes. It sends standard desktop notifications to the session bus.

`fuji settings [overview|network|bluetooth|audio|power|appearance|shell|shortcuts]`
opens one GTK window. `panels/settings/assets.c` caches the sidebar, bar strip,
desktop preview and theme thumbnails, invalidated on image replacement. Overview shares
adjustments and device subscriptions with the hardware pages. The bar and notification
service expose Stay Awake and Do Not Disturb as stateful D-Bus actions.
`lib/preferences.c` watches `$XDG_STATE_HOME/fuji/shell.ini` (default
`~/.local/state/fuji/shell.ini`). The screenshot script reads the adjacent
`screenshots` path. `fuji idle` applies the timeout to a runtime copy of
`session/hypridle.conf` and replaces itself with Hypridle.

## Clipboard

`fuji-clipboard.service` listens to Hyprland's `ext-data-control-v1` via GDK's
Wayland event queue. It reads only the regular clipboard, skips offers with
sensitive hints, and keeps up to 100 entries and 32 MiB of payloads in RAM.
Text and URI lists are limited to 1 MiB per entry, PNG and JPEG to 16 MiB.
Pins survive eviction but not service restarts. Set the item limit live
in Settings → Shell. To override the default before choosing a limit, run
`systemctl --user edit fuji-clipboard.service` and add:

```ini
[Service]
Environment=FUJI_CLIPBOARD_LIMIT=50
```

Restart with `systemctl --user restart fuji-clipboard.service`. Values are
clamped to 1–500. The picker decodes images when selected and previews the
first 16,384 characters of long text; copying restores the original bytes.

See [desktop shortcuts](../docs/desktop.md#screenshots-and-clipboard)
for capture, clipboard, lock and authentication controls.

## Desktop portals

The broker activates `xdg-desktop-portal-fuji.service` over D-Bus. The client
loads the installed interface definitions from `/usr/share/dbus-1/interfaces`.
The [descriptor](portal/fuji.portal) advertises the seven supported interfaces and
[Hyprland preferences](portal/hyprland-portals.conf) select the implementation per
interface. FileChooser is routed exclusively to Fuji. Settings requests a
directory from the broker's `OpenFile` method for screenshot destinations.
GTK also supplies settings outside Fuji's appearance keys.

Run `make -C fuji/shell check-portal` in a graphical session with Python
and PyGObject. A private bus tests theme updates, cancellation of concurrent
requests and the install policy. Restart the backend with
`systemctl --user restart xdg-desktop-portal-fuji.service` after code changes.

## Fuji Bar

`fuji bar` runs a native GTK layer surface on each display. The user unit
`fuji-bar.service` starts it at login. Restart it with `fuji session restart fuji-bar`.
The layout in [bar.css](bar/bar.css) imports [mountain.css](bar/mountain.css), with
the [GTK palette](themes/styles/mountain.css), [artwork](assets/logos/) and [variable status font](assets/fonts/).
The cup beside the workspaces inhibits idle locking through Hypridle.
The bell toggles `fuji dnd` and follows the notification service's session state.
`fuji-modes.service` owns `$XDG_RUNTIME_DIR/fuji-modes` until the desktop session
stops. It runs no background process. Only the two on/off choices are stored;
the bar requests a new inhibitor from Hypridle after either service restarts.

The mountain uses the theme accent automatically. To change the sun, moon,
or silhouette, add a `#custom-fuji.theme-blue-hour` rule in
[mountain.css](bar/mountain.css). See `theme-snowfall` for a moon.
