# Appearance

## Fuji themes

Press `Super+Shift+T` to open Settings → Appearance.
Click a card, or use the arrow keys or `hjkl` and press `Enter`. The check
mark shows your current theme. Close the floating window with `Esc` or `Super+Q`.

Press `Tab` from the gallery and `Enter` to open **Interface font**. Preview
Inter (default), Source Sans 3, IBM Plex Sans, Noto Sans, Atkinson Hyperlegible,
Roboto, Lato or Open Sans with the arrows. `Tab` lets you edit the sample.
`Enter` applies the font and `Esc` cancels. Adjust text from 90% to 120%;
**Reset** restores Inter at 100%. Kitty keeps its own font and size.

Fuji updates live. Other apps may need reopening. The choice is saved in
`~/.local/state/fuji/font`. Fuji updates the desktop font through GSettings and
points its managed Fontconfig link at a per-user copy in `toolkits/`.
Reset reconnects the original default.

The grid lists all themes alphabetically and highlights the current one in its accent. **Sumi Fuji** is
the default. Your choice stays on every workspace and display until you
choose another theme.

ThinkPad Lain pairs a ThinkPad wallpaper with a Mountain-red palette.

The wallpaper, Fuji Bar miniature, active tab, clock, launcher
card and selection (`Super+S` or `Ctrl+Space`), and focused window borders
follow the same theme.
Your choice persists in `~/.local/state/fuji/selection`. You can also select
a theme by ID or print the current ID and accent from a terminal:

```bash
fuji select cedar-mist
fuji current
```

## Wallpaper and bar artwork

Settings and the launcher both use `~/.local/share/fuji/resources/wallpapers/<theme>.jpg`. After
replacing a wallpaper restart `fuji-launcher` to reload its portrait. Settings
caches thumbnails in `~/.cache/fuji/`. See [how to add a theme](../development/themes.md#add-a-fuji-theme)
for the catalog format and launcher crop settings.

Fuji Bar uses a mountain silhouette with each theme's colors and sky.
Snowfall and After hours have a crescent moon;
Offshore and Undertow have no sun or moon.
Mist, rain, and snow at Mount Fuji change the mountain's
shading using [Open-Meteo](https://open-meteo.com/) data refreshed every
30 minutes. Offline, it uses the clear palette.

The brightness, volume, and microphone overlays use the desktop theme.
Brightness changes the light over Fuji. Audio levels raise the wave,
and muting puts out the boat's lantern. Preview an overlay without changing
a setting with `fuji level volume show`
(or substitute `brightness` or `mic`).

## Artwork credits

Still garden adapts [artwork by Saga Alayyoubi](https://wallhaven.cc/w/dp19wl).
ThinkPad Lain recolors the supplied `thinkpad.png` wallpaper (artist unknown) in Mountain red.
