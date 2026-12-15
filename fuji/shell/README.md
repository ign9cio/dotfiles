# Fuji Shell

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
or background theme process is needed. Open a monitor and select a different
accent to see the graphs change without resetting history. After editing the
catalog, run `fuji refresh` to apply it to open clients.

`lib/ui.c` provides the shared GTK window, panel, labels, Escape handling and
base stylesheet. The OSD uses just the theme library and its own layer surface.

The [system panels](../README.md#system-controls) share a GTK runtime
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
opens one GTK window. `panels/settings/assets.c` caches the two 2× wallpaper
crops and grid thumbnails, invalidated on image replacement. Overview shares
adjustments and device subscriptions with the hardware pages. The bar and notification
service expose Stay Awake and Do Not Disturb as stateful D-Bus actions.
`lib/preferences.c` watches `$XDG_STATE_HOME/fuji/shell.ini` (default
`~/.local/state/fuji/shell.ini`). The screenshot script reads the adjacent
`screenshots` path. `fuji idle` applies the timeout to a runtime copy of
`hypridle.conf` and replaces itself with Hypridle.

## Add a Fuji theme

You need a JPEG and one line in [themes](themes). Development mode links
this directory to `~/.config/fuji`, so edits here are picked up directly.

1. Choose a unique lowercase ID with hyphens, such as `blue-hour`. Save the
   wallpaper as `views/blue-hour.jpg`. A 16:9 image fills the theme card.
2. Insert a line in `themes` in alphabetical order by title. The picker uses
   the file order. Use a single space between fields:

   ```text
   blue-hour 8a98ac 195 101625 213961 85b4d0 fff5d5 moon,trees,gate Blue hour
   ```

   | Field | Example | Meaning |
   | --- | --- | --- |
   | ID | `blue-hour` | Filename without `.jpg`, also used by `fuji select` |
   | Accent | `8a98ac` | Six hex digits without `#` |
   | Launcher crop | `195` | Left edge of the launcher portrait, in pixels |
   | Ink | `101625` | Darkest silhouettes and deep water |
   | Sky | `213961` | Top of the sky |
   | Horizon | `85b4d0` | Bottom of the sky |
   | Light | `fff5d5` | Glow and reflections |
   | Scene | `moon,trees,gate` | Overlay details, comma-separated without spaces |
   | Title | `Blue hour` | Display name, including any spaces |

3. Reopen the picker with `Super+Shift+T` and choose the card, or run
   `fuji select blue-hour`. Open the launcher with `Super+S` to
   check the crop. Fuji scales the image to 332 px tall and shows a 201 px
   wide slice. Start at `195` for a centered 16:9 image. Increase the offset
   to show more of the right side, or decrease it to show more of the left.
   Run `fuji refresh` after editing the crop.

## Volume, microphone and brightness overlays

Copy the four colors and scene from any existing row or mix your own. Use
six hex digits without `#` for each color. Use `plain` for the basic sun
and mountain, or combine these details:

- Sky: choose `moon`, `accent-sun`, or `ocean` (cloud bank without a sun or moon).
- Scenery: add `clouds`, `rain`, `ridges`, or `trees`.
- Landmark: choose one of `gate`, `train`, `cabin`, or `shops`.
- Foreground: choose one of `petals`, `leaves`, `fans`, or `snow`.

Preview the active theme with `fuji level volume show` or
`fuji level brightness show`. The running overlay tracks the active
theme, so use `fuji refresh` after editing the catalog.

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

See [desktop shortcuts](../README.md#screenshots-and-clipboard)
for capture, clipboard, lock and authentication controls.

## Desktop portals

The broker activates `xdg-desktop-portal-fuji.service` over D-Bus. The client
loads the installed interface definitions from `/usr/share/dbus-1/interfaces`.
The [descriptor](fuji.portal) advertises the seven supported interfaces and
[Hyprland preferences](hyprland-portals.conf) select the implementation per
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
the GTK palette, artwork and variable status font under [styles](styles/).
The cup beside the workspaces inhibits idle locking through Hypridle.
The bell toggles `fuji dnd` and follows the notification service's session state.
`fuji-modes.service` owns `$XDG_RUNTIME_DIR/fuji-modes` until the desktop session
stops. It runs no background process. Only the two on/off choices are stored;
the bar requests a new inhibitor from Hypridle after either service restarts.

The mountain uses the theme accent automatically. To change the sun, moon,
or silhouette, add a `#custom-fuji.theme-blue-hour` rule in
[mountain.css](bar/mountain.css). See `theme-snowfall` for a moon.
