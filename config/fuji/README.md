# Fuji

## Native clients

`~/.config/scripts/fuji build` compiles the GTK clients into
`$XDG_CACHE_HOME/fuji/build` (normally `~/.cache/fuji/build`). Launching a
client also rebuilds it if its sources changed. From the repository, run
`make -C config/fuji check` for a build and an isolated theme integration test.
Restart `fuji-launcher`, `fuji-notifications` or `fuji-osd` with
`~/.config/scripts/fuji session restart SERVICE` after editing resident clients.

The [fuji script](../scripts/fuji) owns the catalog and persistent selection.
It publishes an atomic `active.theme` snapshot in the cache. `lib/theme.c`
reads it once, then watches for changes while a client is open. No polling
or background theme process is needed. Open a monitor and select a different
accent to see the graphs change without resetting history. After editing the
catalog, run `~/.config/scripts/fuji refresh` to apply it to open clients.

`lib/ui.c` provides the shared GTK window, panel, labels, Escape handling and
base stylesheet. The OSD uses just the theme library and its own layer surface.

The [system panels](../../install/README.md#system-controls) share `lib/control.c`
and `controls.css`. They subscribe to changes while open. `battery.c` runs
without GTK and watches UPower's aggregate display device. `lib/events.c`
defines the notification text, urgency and replacement tags for battery and
radio changes. It sends standard desktop notifications to the session bus.

## Add a Fuji theme

You need a JPEG and one line in [themes](themes). The desktop installer links
this directory to `~/.config/fuji`, so edits here are picked up directly.

1. Choose a unique lowercase ID with hyphens, such as `blue-hour`. Save the
   wallpaper as `views/blue-hour.jpg`. A 16:9 image fills the selector preview.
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
   `~/.config/scripts/fuji select blue-hour`. Open the launcher with `Super+S` to
   check the crop. Fuji scales the image to 332 px tall and shows a 201 px
   wide slice. Start at `195` for a centered 16:9 image. Increase the offset
   to show more of the right side, or decrease it to show more of the left.
   Run `~/.config/scripts/fuji refresh` after editing the crop.

## Volume, microphone and brightness overlays

Copy the four colors and scene from any existing row or mix your own. Use
six hex digits without `#` for each color. Use `plain` for the basic sun
and mountain, or combine these details:

- Sky: choose `moon`, `accent-sun`, or `ocean` (cloud bank without a sun or moon).
- Scenery: add `clouds`, `rain`, `ridges`, or `trees`.
- Landmark: choose one of `gate`, `train`, `cabin`, or `shops`.
- Foreground: choose one of `petals`, `leaves`, `fans`, or `snow`.

Preview the active theme with `~/.config/scripts/level volume show` or
`~/.config/scripts/level brightness show`. The running overlay tracks the active
theme, so use `~/.config/scripts/fuji refresh` after editing the catalog.

## Desktop portals

The broker activates `xdg-desktop-portal-fuji.service` over D-Bus. The client
loads the installed interface definitions from `/usr/share/dbus-1/interfaces`.
The [descriptor](fuji.portal) advertises the seven supported interfaces and
[Hyprland preferences](hyprland-portals.conf) select the implementation per
interface. GTK also supplies settings outside Fuji's appearance keys.

Run `make -C config/fuji check-portal` in a graphical session with Python
and PyGObject. A private bus tests theme updates, cancellation of concurrent
requests and the install policy. Restart the backend with
`systemctl --user restart xdg-desktop-portal-fuji.service` after code changes.

## Fuji Bar

`fuji bar` runs a native GTK layer surface on each display. The user unit
`fuji-bar.service` starts it at login. Restart it with `fuji session restart fuji-bar`.
The layout in [bar.css](bar.css) imports the existing mountain artwork and
GTK palette from `config/waybar`. Waybar itself is not required.

The mountain uses the theme accent automatically. To change the sun, moon,
or silhouette, add a `#custom-fuji.theme-blue-hour` rule in
[style.css](../waybar/style.css). See `theme-snowfall` for a moon.
