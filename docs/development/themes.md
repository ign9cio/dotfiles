# Theme authoring

## Which asset controls this?

| Change | Source → consumer |
| --- | --- |
| Theme choice, accent, wallpaper | [Catalog](../../fuji/resources/catalog) and [JPEGs](../../fuji/resources/wallpapers) → [catalog.c](../../fuji/src/lib/catalog.c) → [live subscribers](architecture.md#state-and-events). The accent belongs to the theme. |
| Preview or crop | [Settings cache](../../fuji/src/panels/settings/assets.c), [miniature desktop](../../fuji/src/panels/settings/preview.c), [launcher portrait](../../fuji/src/services/launcher.c) |
| Bar mountain and sky | [Logo SVGs](../../fuji/resources/logos) and [bar selectors](../../fuji/resources/styles/bar-mountain.css) import the [shell palette](../../fuji/resources/styles/mountain.css) |
| Engawa lock screen | [Hyprlock](../../fuji/hypr/hyprlock.conf) places the [neutral mountain](../../fuji/resources/logos/engawa.png) over a sun in the theme accent. Hyprlock 0.9.8 needs a raster image here. |
| Dialog and notification symbols | [Fuji icon theme](../../fuji/resources/icons/Fuji) for clipboard and portal; [alert SVGs](../../fuji/resources/alerts) for CLI notifications |
| Battery status glyphs | Edit [FujiStatus.svg](../../fuji/resources/fonts/FujiStatus.svg), run `python3 fuji/resources/fonts/build.py` with FontTools, review the resulting TTF and check the bar at multiple charge levels. Only the TTF ships. |
| Toolkit defaults | [Upstream Mountain GTK theme and icons](../../installer/resources/mountain/source.sh), [Kitty](../../config/kitty/mountain.conf) |
| Upstream Mountain GTK and icons | [Revision and SHA-256](../../installer/resources/mountain/source.sh) are checked during [setup](../../installer/modules/appearance.sh). Review the [license](../../installer/resources/mountain/LICENSE) and both archive subtrees when updating the pin. |

Keep the original JPEGs in Git. Add [artwork credits](../desktop/appearance.md#artwork-credits)
and run `make -C fuji OUT="$(mktemp -d)" check`. Keep IDs stable so saved
selections work. If changing the default, update both `catalog.c` and the
[startup wallpaper](../../fuji/hypr/hyprpaper.conf).

## Add a Fuji theme

You need a JPEG and one line in [the catalog](../../fuji/resources/catalog).
Full setup links `~/.local/share/fuji` to the checkout's `fuji/` directory.

1. Choose a unique lowercase ID with hyphens, such as `blue-hour`. Save the
   wallpaper as `fuji/resources/wallpapers/blue-hour.jpg`. A 16:9 image fills the theme card.
2. Insert a line in `fuji/resources/catalog` in alphabetical order by title. The picker uses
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
