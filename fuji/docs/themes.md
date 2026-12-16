# Theme authoring

## Which asset controls this?

| Change | Source → consumer |
| --- | --- |
| Theme choice, accent, wallpaper | [Catalog](../shell/themes/catalog) and [JPEGs](../shell/themes/wallpapers/) → [catalog.c](../shell/lib/catalog.c) → [live subscribers](architecture.md#state-and-events). The accent belongs to the theme. |
| Preview or crop | [Settings cache](../shell/panels/settings/assets.c), [miniature desktop](../shell/panels/settings/preview.c), [launcher portrait](../shell/services/launcher.c) |
| Bar mountain and sky | [Logo SVGs](../shell/assets/logos/) and [bar selectors](../shell/bar/mountain.css) import the [shell palette](../shell/themes/styles/mountain.css) |
| Dialog and notification symbols | [Fuji icon theme](../shell/assets/icons/Fuji/) for clipboard and portal; [alert SVGs](../shell/assets/alerts/) for script notifications |
| Battery status glyphs | Edit [FujiStatus.svg](../shell/assets/fonts/FujiStatus.svg), run `python3 fuji/shell/assets/fonts/build.py` with FontTools, review the resulting TTF and check the bar at multiple charge levels. Only the TTF ships. |
| Toolkit defaults | [Shared GTK rules](../config/gtk/mountain-widgets.css), [GTK 3](../config/gtk-3.0/), [GTK 4](../config/gtk-4.0/), [Qt colors](../config/qtengine/mountain.colors), [Kitty](../config/kitty/mountain.conf) |
| Upstream Mountain GTK and icons | [Revision and SHA-256](../config/mountain/source.sh) are shared by [development setup](../installer/desktop.sh) and the [package](../packaging/PKGBUILD). Review the [license](../config/mountain/LICENSE) and both archive subtrees when updating the pin. |
| Live installer artwork | [ISO Makefile](../iso/Makefile) embeds a JPEG, accent, logo and default interface family at build time. See [preview instructions](../iso/README.md#try-the-interface). |

Keep the original JPEGs in Git for offline setup. Record attribution alongside
the [existing artwork credits](desktop.md#fuji-themes). Run `make check-fuji
check-shell check-iso` and the [package check](testing.md#package-and-vm).
When renaming an ID, check saved selections and legacy paths in `catalog.c`,
the [startup wallpaper](../config/hypr/hyprpaper.conf) and ISO `THEME`.

## Add a Fuji theme

You need a JPEG and one line in [the catalog](../shell/themes/catalog). Development mode links
`fuji/shell/` to `~/.config/fuji`, so edits here are picked up directly.

1. Choose a unique lowercase ID with hyphens, such as `blue-hour`. Save the
   wallpaper as `fuji/shell/themes/wallpapers/blue-hour.jpg`. A 16:9 image fills the theme card.
2. Insert a line in `fuji/shell/themes/catalog` in alphabetical order by title. The picker uses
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

3. Run `fuji session restart fuji-panels` to reload the list, then open the picker with `Super+Shift+T` and choose the card, or run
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
