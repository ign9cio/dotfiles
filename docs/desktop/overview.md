# Using the Fuji desktop

[Overview](../../README.md) · [Shortcuts](shortcuts.md) · [Appearance](appearance.md) · [Applications](apps.md)

Press `Super+S` or `Ctrl+Space` to open the launcher. Type an app name,
abbreviation or keyword. Navigate with the arrows, Tab, Page Up/Down or
the scroll wheel. Press Enter to launch or Escape to cancel.

## System controls

Click the mountain at the top left of Fuji Bar or press `Super+,` to open
Settings → Overview. `Ctrl+K` searches pages by name or keyword;
Enter opens the first match. Use `Alt+Left` and `Alt+Right` to switch pages.
All eight pages share a 1000 × 700 default window. On smaller displays or
with larger text, scroll the sidebar and page independently.
Network, Bluetooth, Sound and Battery & power open in this same window.
Appearance changes the theme, interface font and size. The accent follows the theme.
In Shell, **Status bar** previews the bar and sets visible controls, clock
format and hover levels. **Session & capture** sets idle locking, clipboard
capacity, screenshot destination, overlay position and notification duration.
Shortcuts is a searchable reference.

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
to open the respective panel. Bluetooth appears only when an adapter is
present, even if powered off. Connected Bluetooth and disconnected networks
use the theme accent. Right-click Bluetooth or Network to toggle the
corresponding radio when available. Middle-click
the speaker for Media, the date for notifications or the clock for Session.
Click the cup beside the workspaces to toggle Stay Awake. Steam in the theme
accent means idle locking is paused. On laptops, Stay Awake also asks logind
to ignore lid closure, even on battery. Hover over the cup to check the
inhibitor. Turning it off restores normal lid behavior. Manual suspend,
manual locking and before-sleep locking still work.
Stay Awake and Do Not Disturb survive individual service
restarts and Hyprland configuration reloads. Both reset to off when you restart the full
Fuji session or log out.
Click the bell to toggle Do Not Disturb. A crossed-out bell in the theme
accent means only critical alerts can interrupt you, as in `Super+N`.
Click the power button at the far right for Suspend, Log out, Restart or
Shut down. Change power profiles in Battery & power (`Super+Shift+P`).
Wi-Fi uses NetworkManager profiles and prompts for new WPA personal networks.
Enterprise networks need a saved profile. Fuji uses the audio and Bluetooth
services configured in Arch. Select PipeWire for audio in `archinstall`;
for Bluetooth, include `bluez` and `bluez-utils` if the selected profile
doesn’t provide them, and enable `bluetooth.service` on the installed system.
Bluetooth discovery ends on close.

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
Previews are local. See [limits and configuration](../../fuji/README.md#clipboard).

## Locking and authentication

`Super+Shift+L` or `fuji lock` opens **Engawa**, Fuji’s Hyprlock layout.
It uses your wallpaper, accent, interface font and clock format. The bottom
row shows the time, date, password field, keyboard layout and battery
level when available. An amber field indicates Caps Lock. Start typing
your login password and press Enter to unlock.

`fuji-idle.service` uses Hypridle to lock after five minutes of inactivity by
default, on logind lock requests and before sleep. Adjust the timeout in
**Settings → Shell**. Changing it restarts Hypridle and restores Stay Awake if enabled.
The unit requires Hyprlock's PAM file.

`fuji-auth.service` registers a graphical Polkit agent for the login session.
Expand **Details** for the action ID. When several accounts are eligible,
choose one before entering the password. `Esc` and `Super+Q` cancel.

## Desktop dialogs

In the Fuji login, Fuji is the sole FileChooser backend. GTK 3, GTK 4 and Qt are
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

After installing, log out and select **Fuji** so the broker reads the new routes.
To revert one interface, replace the `~/.config/xdg-desktop-portal/fuji-portals.conf`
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

The Fuji login imports the Wayland session environment into D-Bus and systemd
before starting `fuji-session.target`. The target starts Hyprpaper,
Fuji notifications, the launcher, the level overlay, clipboard history,
idle locking, the Polkit agent, the battery watcher and theme initialization.
The overlay listens for level changes without drawing while hidden.
The Fuji target starts the bar. The [Docker notifier](../services/docker.md#container-notifications)
starts at graphical login. Logging out stops the graphical units.
Restarting Hyprpaper restores the saved wallpaper.

Both reload shortcuts reread Hyprland's configuration and restart Fuji's
shell services. `Super+Ctrl+Shift+R` first rebuilds the clients and proceeds
only if the build succeeds. `Super+Shift+R` uses the existing binaries.
Restarting closes Fuji panels, clears clipboard and notification history, and turns
off Stay Awake and Do Not Disturb. Hyprland, open applications, wallpaper,
portal dialogs and saved preferences stay in place.

```bash
fuji session status
fuji reload                    # Super+Shift+R
fuji reload --build            # Super+Ctrl+Shift+R
fuji session restart           # shell services only
fuji session restart fuji-bar  # or another listed service
```

## Performance monitor

Press `Super+P` to open or close the floating Fuji monitor. `Esc` or
`Super+Q` also closes it. The monitor samples once per second while open.
Each card shows the device model, temperature and utilization. Below the
graphs you'll find clock speeds, CPU core and thread counts, and GPU memory
usage. When power readings are unavailable, the CPU card shows the one-minute
load average and NVIDIA cards show fan speed if available.

The graphs start with a five-second window and expand to the last minute of
activity. Closing the monitor clears the history. Fuji uses the driver's
`gpu_busy_percent` counter when available. Otherwise it checks the first NVIDIA
GPU through NVML (`nvidia-utils`) while the panel is open. Hover over the graphs
for load averages and VRAM usage, or the bars for swap and available disk
space. The bottom row shows network and disk rates across physical devices.
The capacity bars show memory and root filesystem (`/`) usage. As with
`df`, the disk percentage excludes reserved space.

Run `fuji monitor` to start it from a terminal.
