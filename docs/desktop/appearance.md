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
`~/.local/state/fuji/font`. For custom typography, Fuji points its managed
GTK, Qt and Fontconfig links at per-user copies in the adjacent `toolkits/`
directory. Reset reconnects the original defaults.

The grid lists all themes alphabetically and highlights the current one in its accent. **Sumi Fuji** is
the default. Your choice stays on every workspace and display until you
choose another theme.

The wallpaper, Fuji Bar miniature, active tab, clock, launcher
card and selection (`Super+S` or `Ctrl+Space`), and focused window borders
follow the same theme.
Your choice persists in `~/.local/state/fuji/selection`. You can also select
a theme by ID or print the current ID and accent from a terminal:

```bash
fuji select cedar-mist
fuji current
```

Use `Super+S` or `Ctrl+Space` to toggle Fuji Launcher. Type an app name,
abbreviation or keyword. Use arrows, Tab, Page Up/Down or scroll to navigate,
Enter or click to launch, and Esc to cancel. The launcher watches for new apps.

Settings and the launcher both use `~/.local/share/fuji/resources/wallpapers/<theme>.jpg`. After
replacing a wallpaper restart `fuji-launcher` to reload its portrait. Settings
caches thumbnails in `~/.cache/fuji/`. See [how to add a theme](../development/themes.md#add-a-fuji-theme)
for the catalog format and launcher crop settings.

Fuji Bar uses the First light silhouette with each print's colors and sky.
Snowfall, Winter, After hours, and Snow line have a crescent moon;
Offshore and Undertow have no sun or moon.
Mist, rain, and snow at Mount Fuji change the mountain's
shading using [Open-Meteo](https://open-meteo.com/) data refreshed every
30 minutes. Offline, it uses the clear palette.

The brightness, volume, and microphone overlays use the desktop theme.
Brightness changes the light over Fuji. Audio levels raise the wave,
and muting puts out the boat's lantern. Preview an overlay without changing
a setting with `fuji level volume show`
(or substitute `brightness` or `mic`).
The installer links `~/.local/bin/fuji` to the same entry point as the
shortcuts. Run `fuji help` to see the commands.
Fuji Bar watches `~/.cache/fuji/active.theme` so theme changes apply in place.

Still garden adapts [artwork by Saga Alayyoubi](https://wallhaven.cc/w/dp19wl).
Contour traces Mount Fuji at 40 m intervals using
[Mapzen Terrain Tiles](https://github.com/tilezen/joerd/blob/master/docs/attribution.md).
