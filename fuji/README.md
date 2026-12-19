# Fuji

Fuji provides the bar, launcher, Settings, notifications and other desktop
controls for Hyprland. The [full profile](../installer/profiles/)
builds the native clients and links this directory to `~/.local/share/fuji`.
For everyday use see the [desktop guide](../docs/desktop/overview.md).

[Architecture](../docs/development/architecture.md) · [Change recipes](../docs/development/fuji.md) · [Themes](../docs/development/themes.md) · [Checks](../docs/development/testing.md)

## Client index

Each row names a binary under `~/.local/lib/fuji/`. Follow a row rather than searching for the
name shown in the UI. Unit files live in [integration/systemd](integration/systemd).

| Binary | Where to change behavior | Owner or entry |
| --- | --- | --- |
| `fuji` | [CLI parsing, action routing, lock, idle, weather](src/main.c), [screenshots](src/cli/screenshot.c), [reload](src/cli/reload.c) | `~/.local/bin/fuji` |
| `panels` | [Window registry](src/panels/panels.c), [Settings](src/panels/settings/settings.c), [shared controls](src/panels/control.c), [CSS](resources/styles/controls.css) | `fuji-panels` |
| `bar` | [Outputs and layout](src/bar/bar.c), [workspaces](src/bar/bar-workspaces.c), [devices, modes and clock](src/bar/bar-status.c), [tray](src/bar/bar-tray.c) | `fuji-bar` |
| `notifications` | [Toast queue, center, DND](src/notifications/notifications.c), [D-Bus API](integration/dbus/notifications.xml), [style](resources/styles/notifications.css) | `fuji-notifications` |
| `clipboard` | [Picker](src/clipboard/clipboard.c), [Wayland offers](src/clipboard/clip-watch.c), [previews](src/clipboard/clip-preview.c) | `fuji-clipboard` |
| `launcher` | [Application discovery and search](src/services/launcher.c), [style](resources/styles/launcher.css) | `fuji-launcher` |
| `osd` | [Cairo artwork, meter and animation](src/services/osd.c), [level input](src/cli/level.c) | `fuji-osd` |
| `auth` | [Polkit agent](src/services/auth.c), [style](resources/styles/auth.css) | `fuji-auth` |
| `battery` | [UPower thresholds](src/services/battery.c), [notification messages](src/lib/events.c) | `fuji-battery` |
| `xdg-desktop-portal-fuji` | [Request dispatch](src/portal/xdg-desktop-portal-fuji.c), [files](src/portal/portal-files.c), [print](src/portal/portal-print.c), [other dialogs](src/portal/portal-dialogs.c), [style](resources/styles/portal.css) | `xdg-desktop-portal-fuji` |

Within `panels`, [calendar](src/panels/calendar.c), [media](src/panels/media.c),
[session menu](src/panels/session.c), [monitor](src/panels/monitor.c) and [region selection](src/panels/region.c)
are separate from [Settings pages](../docs/development/fuji.md#settings).
The display name **Observatory** refers to `monitor`. Locking and idling use
[Hyprlock](hypr/hyprlock.conf) and [Hypridle](hypr/hypridle.conf) templates.

## Native clients

Setup installs `fuji` in `~/.local/bin`. Run `fuji help` for
commands or `fuji session status` for individual services. The [compiled
CLI](src/main.c) uses D-Bus for resident clients and executes other clients
directly.

At setup and login, the [Makefile](Makefile) builds clients under
`~/.cache/fuji/build`, installs them in `~/.local/lib/fuji/` and prepares
theme previews. After editing C files, run `fuji build`, then restart the
affected service, for example `fuji session restart fuji-panels`.
For an isolated build, run `make -C fuji OUT="$(mktemp -d)" check` from
the repository root. See [testing](../docs/development/testing.md) for
graphical checks.

The CLI and Settings use [src/lib/catalog.c](src/lib/catalog.c) for the catalog,
saved selection and atomic `active.theme` snapshot in the cache. `src/lib/theme.c`
reads it once, then watches for changes while a client is open. No polling
or background theme process is needed. Open a monitor and select a theme with a different
accent to see the graphs change without resetting history. After editing the
catalog, run `fuji refresh` to apply it to open clients.

`src/lib/ui.c` provides the shared GTK window, panel, labels, Escape handling and
base stylesheet. The OSD draws its own layer surface with Cairo and uses `fuji_face()` for text.

The [system panels](../docs/desktop/overview.md#system-controls) share a GTK runtime
in [src/panels/](src/panels/panels.c). `fuji-panels.service` owns `local.fuji.Panels`.
Settings stays ready; Monitor retains its window after first use and stops
sampling when hidden. Calendar, Media and Session release their windows on
close. Region selection forwards the result to the calling screenshot command.
Restart this runtime with `fuji session restart fuji-panels`.

`src/bar/`, `src/notifications/`, `src/clipboard/` and `src/portal/` each contain an independent
client. Styles and artwork live in [resources/](resources/). Smaller clients live in `src/services/`. `src/services/battery.c` runs
without GTK and watches UPower's aggregate display device. `src/lib/events.c`
defines the notification text, urgency and replacement tags for battery and
radio changes. It sends standard desktop notifications to the session bus.

`fuji settings [overview|network|bluetooth|audio|power|appearance|shell|shortcuts]`
opens one GTK window. `src/panels/settings/assets.c` caches the sidebar, bar strip,
desktop preview and theme thumbnails, invalidated on image replacement. Overview shares
adjustments and device subscriptions with the hardware pages. The bar and notification
service expose Stay Awake and Do Not Disturb as stateful D-Bus actions.
`src/lib/preferences.c` watches `$XDG_STATE_HOME/fuji/shell.ini` (default
`~/.local/state/fuji/shell.ini`). The screenshot command reads the adjacent
`screenshots` path. `fuji idle` applies the timeout to a runtime copy of
`hypr/hypridle.conf` and replaces itself with Hypridle.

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

See [desktop shortcuts](../docs/desktop/overview.md#screenshots-and-clipboard)
for capture, clipboard, lock and authentication controls.

## Desktop portals

The broker activates `xdg-desktop-portal-fuji.service` over D-Bus. The client
loads the installed interface definitions from `/usr/share/dbus-1/interfaces`.
The [descriptor](integration/portal/fuji.portal) advertises the seven supported interfaces and
[Fuji session preferences](integration/portal/fuji-portals.conf) select the implementation per
interface. FileChooser is routed exclusively to Fuji. Settings requests a
directory from the broker's `OpenFile` method for screenshot destinations.
GTK also supplies settings outside Fuji's appearance keys.

Run `make -C fuji OUT="$(mktemp -d)" check-portal` in a graphical session with Python
and PyGObject. A private bus tests theme updates, cancellation of concurrent
requests and the install policy. Restart the backend with
`systemctl --user restart xdg-desktop-portal-fuji.service` after code changes.

## Fuji Bar

`fuji bar` runs a native GTK layer surface on each display. The user unit
`fuji-bar.service` starts it at login. Restart it with `fuji session restart fuji-bar`.
The layout in [bar.css](resources/styles/bar.css) imports [bar-mountain.css](resources/styles/bar-mountain.css), with
the [GTK palette](resources/styles/mountain.css), [artwork](resources/logos) and [variable status font](resources/fonts).
The cup beside the workspaces toggles Stay Awake. The bar inhibits idle
locking through Hypridle and requests a `handle-lid-switch` inhibitor from
logind. The tooltip reports whether the lid inhibitor is held.
The bell toggles `fuji dnd` and follows the notification service's session state.
`fuji-modes.service` owns `$XDG_RUNTIME_DIR/fuji-modes` until the desktop session
stops. It runs no background process. Only the two on/off choices are stored;
the bar reacquires the inhibitors when their owning services return.

The mountain uses the theme accent automatically. To change the sun, moon,
or silhouette, add a `#custom-fuji.theme-blue-hour` rule in
[bar-mountain.css](resources/styles/bar-mountain.css). See `theme-snowfall` for a moon.
