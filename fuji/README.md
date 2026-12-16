# Fuji

Fuji is a keyboard-first Hyprland desktop with a native C/GTK shell.
The desktop includes Ly, Firefox, Kitty, Zsh and Starship, the Mountain
palette, Inter for the interface and FiraCode Nerd Font for the terminal.
Symbols Nerd Font and Fuji Status provide icons. Noto, emoji, CJK and
Liberation fonts cover international text and common web fonts.

For a blank UEFI drive, the [Fuji Core ISO](iso/README.md) boots a native
GTK installer with a terminal fallback. Preview the guided flow with
`make -C fuji/iso preview` from the repository root.

## Install on Arch

Run the following from the repository root as a normal user with `sudo`:

```bash
./fuji/install --dry-run
./fuji/install --activate
```

The installer performs an Arch upgrade, installs the [dependencies](installer/packages.txt)
and build tools, then builds and installs the local `fuji-desktop` package.
`--activate` enables Ly on tty1, NetworkManager, Bluetooth and the bar for
your next session. Reboot and choose **Hyprland** in Ly. Without that flag,
the installer only prepares the desktop.

Pacman owns `/usr/bin/fuji`, the clients under `/usr/lib/fuji/` and the
defaults in `/usr/share/fuji/`. `fuji-setup --activate` links these defaults
for an additional user. Existing shell and prompt configs take precedence.
Other conflicting regular files and directories are moved to timestamped
backups. The package includes a shared, checksum-verified copy of Mountain’s
GTK and icon themes. User setup works offline.
Settings, caches and session data stay in the user's home and runtime directory.

To build a standalone payload, use an Arch build host with `base-devel`,
`wayland-protocols`, `gtk-update-icon-cache` and the libraries used by the
[shell Makefile](shell/Makefile). The build downloads and verifies the two
Mountain ports. Applications, fonts and Ly are only needed on the target.

```bash
./fuji/packaging/build "$HOME/fuji-packages"
```

The [package recipe](packaging/PKGBUILD) selects runtime files from this
directory only. The checkout, compiler, test suite and [VM lab](lab/README.md)
are unnecessary on the target machine. Install `fuji-desktop.pkg.tar.zst`
with `sudo pacman -U`, then run `fuji-setup --activate` as the desktop user.
The [graphical VM check](lab/README.md#test-the-packaged-desktop) exercises
this installation without a source checkout in the guest.

## Development

Use this mode to work directly on the running desktop:

```bash
./fuji/install --dev --activate
fuji build
fuji session restart fuji-bar
```

`~/.config/fuji` points to [shell/](shell/) and the desktop links point
into [config/](config/). The build cache lives in `~/.cache/fuji/build`.
The first development install downloads the same pinned Mountain themes.
For shared code, press `Super+Ctrl+Shift+R` to build and restart Fuji Shell. See the
[shell guide](shell/README.md) for client lifetimes and theme development.

Hyprland detects connected displays. Add optional `monitors.lua`, `input.lua`
or `keybinds.lua` under `~/.config/fuji-local/` to override the defaults
after any user extensions. The same directory can contain `environment.zsh`,
loaded before completion and prompt initialization.

```bash
python3 -m unittest discover -s fuji/tests
make -C fuji/shell check
```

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

The grid lists all themes alphabetically and highlights the current one in its accent. **First light** is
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

Settings and the launcher both use `~/.config/fuji/views/<theme>.jpg`. After
replacing a wallpaper restart `fuji-launcher` to reload its portrait. Settings
caches thumbnails in `~/.cache/fuji/`. See [how to add a theme](shell/README.md#add-a-fuji-theme)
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

## System controls

Click the mountain at the top left of Fuji Bar or press `Super+,` to open
Settings → Overview. `Ctrl+K` searches pages by name or keyword;
Enter opens the first match. Use `Alt+Left` and `Alt+Right` to switch pages.
Network, Bluetooth, Sound and Battery & power open in this same window.
Appearance changes the wallpaper and accent. Shell previews the bar, selects
its visible controls and clock format, and sets hover levels, idle locking,
clipboard capacity, screenshot destination, overlay position and notification
duration. Shortcuts is a searchable reference.

Run `fuji` with the command below, or use the shortcut.
Repeat it to close the panel, or click outside it. `Esc` and `Super+Q` close the focused panel.
Fuji panels, including Settings, the monitor, launcher and clipboard, stay
visible when you switch workspaces.
Use Tab and Shift+Tab to navigate, Space to activate buttons, and arrows to
adjust levels or move through the calendar.

| Shortcut | Command | Controls |
| --- | --- | --- |
| `Super+,` | `settings` | Overview, hardware, appearance, shell and shortcuts |
| `Super+A` | `audio` | Device ports, defaults, app routing, volume, mute and card profiles |
| `Super+W` | `network` | Ethernet, Wi-Fi, saved profiles and interfaces |
| `Super+Shift+B` | `bluetooth` | Power, discovery, pairing, connection and removal |
| `Super+Shift+P` | `power` | Charge, estimate, health, cycles when available and power profiles |
| `Super+Shift+C` | `calendar` | Local clock, Monday-first calendar and selected ISO week |
| `Super+Shift+M` | `media` | Current artwork and controls for each MPRIS player |
| `Super+Shift+Q` | `session menu` | Confirm suspend, logout, restart or shutdown |

Calendar uses the arrow keys for days and weeks, Page Up/Down for months and
`T` for today. The selected date's ISO week appears at the bottom right.
Use Left/Right and Enter to choose a power profile or session action.
The session confirmation starts on **Cancel**.

In Audio, the **Output** and **Input** cards select the system defaults.
Use `1`–`4` to switch between **Playback**, **Recording**, **Devices** and
**Profiles**. An app set to **System default** follows device changes. Choose
a specific device to keep that stream there, even if it is currently the default.
**Reset all routing** returns all active playback and recording streams to the
system defaults. In Recording, select an output monitor to capture desktop audio.

**Devices** changes ports (such as speakers or headphones) for every stream
using that device. **Profiles** selects a hardware configuration per card.
Volume sliders support amplification up to 153%.

In Network, click the **IP** or **Gateway** value on either card to copy it.
Use `1`–`3` for **Nearby**, **Saved** and **Interfaces**. Nearby
includes hidden network setup. **Manage** lets you change auto-connect,
priority and personal Wi-Fi passwords, or forget a profile. Interfaces also lists
externally managed tunnels and bridges. `fuji wifi` remains an alias.

Fuji Bar shows workspaces 1–5 plus additional numbered workspaces in use.
Click one to focus it, or scroll to cycle through existing workspaces.
Right-click a tray icon for its menu. Hover over audio or battery to reveal
the percentage. Click audio or microphone to mute, scroll to adjust, or
right-click for the mixer. Click Network, Bluetooth, battery, date or time
to open the respective panel. Right-click a radio to toggle it. Middle-click
the speaker for Media, the date for notifications or the clock for Session.
Click the cup beside the workspaces to toggle Stay Awake. Steam in the theme
accent means idle locking is paused. Manual and before-sleep
locking still work. Stay Awake and Do Not Disturb survive individual service
restarts and Hyprland configuration reloads. Both reset to off when you restart the full
Fuji session or log out.
Click the bell to toggle Do Not Disturb. A crossed-out bell in the theme
accent means only critical alerts can interrupt you, as in `Super+N`.
Click the power button at the far right for Suspend, Log out, Restart or
Shut down. Change power profiles in Battery & power (`Super+Shift+P`).
Wi-Fi uses NetworkManager profiles and prompts for new WPA personal networks.
Enterprise networks need a saved profile. Bluetooth discovery ends on close.

`fuji-battery.service` watches UPower independently of Fuji Bar. While discharging,
25% and 10% trigger critical alerts. Full charge sends a normal notification.

## Screenshots and clipboard

Press `Print` to drag a region. Drag the selection to move it or the handles
to resize it. Arrows nudge; `Shift` resizes and `Ctrl` changes the step to
10 pixels. Press `Enter` to capture or hold `Shift` when releasing the
mouse to skip confirmation. `Esc` or `Super+Q` cancels. `Super+Print` captures
the desktop and `Shift+Print` the focused window. Captures are copied as PNG
and saved in `~/screenshots` by default. Choose another destination in
**Settings → Shell → Save screenshots to**.

`Super+Shift+V` opens clipboard history. Type to search, use arrows to
select, `Enter` to copy, `Ctrl+P` to pin and `Del` to remove. `Space` expands
the preview (`Shift+Space` when searching); `Page Up`/`Page Down` scroll it.
Items and pins stay in memory until logout or `fuji-clipboard` restarts.
The service ignores the primary selection and password-manager hints marked
sensitive. Unmarked text, including commands and URLs, is kept like other text.
Previews are local. See [limits and configuration](shell/README.md#clipboard).

## Locking and authentication

`Super+Shift+L` or `fuji lock` starts Hyprlock with the
current wallpaper and accent. Enter your login password to unlock.
`fuji-idle.service` uses Hypridle to lock after five minutes of inactivity by
default, on logind lock requests and before sleep. Adjust the timeout in
**Settings → Shell**. Changing it restarts Hypridle and restores Stay Awake if enabled.
The unit requires Hyprlock's PAM file.

`fuji-auth.service` registers a graphical Polkit agent for the login session.
Expand **Details** for the action ID. When several accounts are eligible,
choose one before entering the password. `Esc` and `Super+Q` cancel.

## Desktop dialogs

Fuji is the sole FileChooser backend in Hyprland. GTK 3, GTK 4 and Qt are
configured to request portal dialogs. Fuji also handles Open With, permission prompts, account
sharing, launcher installation and printing. It publishes dark appearance
and the theme accent. Hyprland handles capture and global shortcuts. GTK
provides other settings, notification forwarding, email, inhibition and
lockdown policy. Apps that implement their own dialogs can bypass the portal.

Try a Firefox file upload or a download that asks for a destination.
In the file list, use `Ctrl+L` for
a path, `Ctrl+F` to search, `Ctrl+H` to show hidden files and `Space` for
a preview. In Save As, use **Browse folders** to change the destination.
Press `Esc` or `Super+Q` to cancel. Sharing, installation and replacement
require explicit confirmation.

After installing, log out and back in so the broker reads the new routes.
To revert one interface, replace the `~/.config/xdg-desktop-portal/hyprland-portals.conf`
symlink with a local copy, remove the relevant line and restart
`xdg-desktop-portal.service` with `systemctl --user` when no dialogs or
screen shares are active.

## Notifications

`Super+N` or a right-click on the bar bell toggles the bottom-right
notification center. Each message has its own icon, time and dismiss button.
Moving the pointer away leaves the center open. Click outside, switch workspaces or press
`Super+N` again to close it. It keeps the latest 60
notifications in memory until cleared, logout or daemon restart. Transient
messages disappear on expiry. Use **×** to remove an item or **Clear all**
to empty the history. **Do not disturb** silences noncritical popups while
keeping history. It resets at the end of the desktop session.

Click a toast to invoke its default action or dismiss it, middle-click for
the first action, or right-click to dismiss all popups. Low-urgency toasts
wait while the active workspace is fullscreen. Try `notify-send "Hello" "From Fuji"`.

## Desktop session

Hyprland imports the Wayland session environment into D-Bus and systemd
before starting `hyprland-session.target`. The target starts Hyprpaper,
Fuji notifications, the launcher, the level overlay, clipboard history,
idle locking, the Polkit agent, the battery watcher and theme initialization.
The overlay listens for level changes without drawing while hidden.
Fuji Bar joins the graphical session when
enabled by `--activate`. Logging out stops the graphical units.
Restarting Hyprpaper restores the saved wallpaper.

`Super+Ctrl+Shift+R` (development only) runs `fuji build` and restarts Fuji
Shell only on success. `Super+Shift+R` restarts the existing binaries.
Restarting closes Fuji panels, clears clipboard and notification history, and turns
off Stay Awake and Do Not Disturb. Hyprland, open applications, wallpaper,
portal dialogs and saved preferences stay in place.

```bash
fuji session status
fuji session restart           # same restart as Super+Shift+R
fuji session restart fuji-bar  # or another listed service
```

## Performance monitor

Press `Super+P` to open or close the floating Fuji monitor. `Esc` or
`Super+Q` also closes it. The monitor samples once per second while open.
CPU and GPU temperatures appear beside their utilization percentages.

The graphs show the last minute of CPU and GPU activity. The GPU card
appears when the driver exposes `gpu_busy_percent`. Hover over the graphs
for load averages and VRAM usage, or the bars for swap and available disk
space. The bottom row shows network and disk rates across physical devices.
The capacity bars show memory and root filesystem (`/`) usage. As with
`df`, the disk percentage excludes reserved space.

Run `fuji monitor` to start it from a terminal.
