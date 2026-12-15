# Installer

Run `bash install/install` from the repository root to see the full CLI.
The script also works from another directory when invoked by its absolute path.
It never runs a default installation: explicitly select `--core`, `--desktop`,
or one or more `--service NAME` options.

## Profiles and phases

| Selector | Packages and configuration |
| --- | --- |
| `--core` | CLI development environment, including OpenCode; no GUI packages or service activation |
| `--desktop` | Desktop packages, graphical configs, wallpapers, and graphical integration units |
| `--service docker` | Docker, Compose, and lazydocker |
| `--service ssh-agent` | OpenSSH and user agent units |
| `--service opencode-tailscale` | Tailscale and the shared server unit; uses the core OpenCode CLI |
| `--service all` | All three headless services above, once each, in dependency order |

Selectors are additive and independent. `--service all` does **not** imply `--core`
or `--desktop`. All installation commands support `--dry-run`, which does not
install packages, download files, create links, or call service managers.

OpenCode is a core NPM package, not a service dependency to install separately.
The `opencode-tailscale` module requires an installed OpenCode CLI; on a new
machine, combine `--core --service opencode-tailscale` or `--core --service all`.

Without `--activate`, service preparation only installs packages and configuration.
Add `--activate` to enable/start selected services. For the desktop profile, this
starts Bluetooth, enables NetworkManager at boot and enables Fuji Bar for the
next graphical session. `--activate` alone is an error.

```bash
bash install/install --core --desktop --service all --dry-run
bash install/install --service docker --activate
```

The repository is the source of truth for managed configuration. Correct symlinks
are left alone; conflicting files, links, and directories are replaced directly,
without backups or config merging. Replacing a directory removes its existing contents.
Private and generated application data stays outside the managed file links.
No Git identity is set, no SSH keys are generated, and no unselected services are
stopped or removed. OpenCode activation explicitly restarts its selected server.
Use `systemctl` directly when you only need to start/stop an already configured service.

## Requirements and package management

- Arch Linux, Bash, Pacman, and a normal user with `sudo` access.
- The first Pacman operation upgrades the system and installs selected dependencies
  with `--needed`. Later operations in the same run do not repeat the upgrade.
- Tailscale uses Arch's `tailscale` package, which provides the CLI, daemon, and
  systemd unit. This is the same package selected by Tailscale's official
  `https://tailscale.com/install.sh` on Arch; it is not a separate upstream binary.
  Unlike the upstream script, our preparation phase deliberately defers starting
  `tailscaled` until `--activate`. No downloaded installer script is executed.
- AUR packages use yay, built as the invoking user only when a selected manifest is
  nonempty and yay is missing. Build directories remain under the user's cache.
- Existing npm is reused. If absent, setup installs NVM v0.40.3 and Node.js 22.
  Global CLI packages go into the user's `~/.local` prefix, never a root-owned
  system prefix. Ensure `~/.local/bin` is on PATH (the core shell config does this).
- OpenCode is pinned to the tested V2 version in `core/packages_npm.txt`. Arch/AUR
  manifests follow rolling repositories; this reproduces configuration, not a
  byte-for-byte OS image. Node/NPM dependency versions other than OpenCode are not locked.
- The desktop profile builds Fuji before retiring the old managed links and
  uninstalling packages listed in [desktop/unnecessary_packages.txt](desktop/unnecessary_packages.txt).
  This includes Waybar, Rofi, Dunst, Slurp and the replaced terminal controls.
- Service activation needs both systemd and a user manager. Preparation can run
  without them. Run from your user login session, not a root shell.

On WSL, enable systemd in `/etc/wsl.conf` if necessary (merge with existing settings):

```ini
[boot]
systemd=true
```

Restart the distro from Windows with `wsl --shutdown` before attempting activation.
WSL services are unavailable while Windows sleeps or the distro is stopped;
systemd/lingering does not guarantee that Windows keeps a distro running or starts
it after reboot. Prefer an always-on Linux host if you need continuous remote access.

## Fuji themes

Press `Super+Shift+T` to open Settings → Appearance.
Click a card, or use the arrow keys or `hjkl` and press `Enter`. The check
mark shows your current theme. Close the floating window with `Esc` or `Super+Q`.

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
caches thumbnails in `~/.cache/fuji/`. See [how to add a theme](../config/fuji/README.md)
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
shortcuts. Run `fuji help` to see the commands. The compiled GLib CLI and
clients build at install and login in `~/.cache/fuji/build/`. After editing
sources, run `fuji build`, then restart the affected resident service.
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
Previews are local. See [limits and configuration](../config/fuji/README.md#clipboard).

## Locking and authentication

`Super+Shift+L` or `fuji lock` starts Hyprlock with the
current wallpaper and accent. Enter your login password to unlock.
`fuji-idle.service` uses Hypridle to lock after five minutes of inactivity by
default, on logind lock requests and before sleep. Adjust the timeout in
**Settings → Shell**. Changing it restarts Hypridle and restores Stay Awake if enabled.
On an existing installation,
install `hyprlock` and `hypridle` with the desktop profile and start
`fuji-idle.service` or log back in. The unit requires Hyprlock's PAM file.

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

Restart Firefox after updating its managed `user.js`. Try a file upload or
a download that asks for a destination. In the file list, use `Ctrl+L` for
a path, `Ctrl+F` to search, `Ctrl+H` to show hidden files and `Space` for
a preview. In Save As, use **Browse folders** to change the destination.
Press `Esc` or `Super+Q` to cancel. Sharing, installation and replacement
require explicit confirmation.

After installing, log out and back in so the broker reads the new routes.
To revert one interface, remove its line from the managed
`~/.config/xdg-desktop-portal/hyprland-portals.conf` and restart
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
idle locking, the Polkit agent, the battery watcher and a one-shot build.
The overlay listens for level changes without drawing while hidden.
Fuji Bar joins the graphical session when
enabled by `--desktop --activate`. Logging out stops the graphical units.
Restarting Hyprpaper restores the saved wallpaper.

`Super+Shift+R` restarts Fuji Shell using the latest compiled binaries.
It closes Fuji panels, clears clipboard and notification history, and turns
off Stay Awake and Do Not Disturb. Hyprland, open applications, wallpaper,
portal dialogs and saved preferences stay in place. Run `fuji build` first
if you edited the source.

```bash
fuji session status
fuji session restart           # same restart as Super+Shift+R
fuji session restart fuji-bar  # or another listed service
```

After pulling these changes on an older installation, run
`bash install/install --desktop --activate` to install dependencies and
retire the previous managed links. Log out and back in to pick up the new
portal routes, user services and keybindings.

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

## Docker

Activation enables the **system** Docker service and adds the actual invoking user
(`id -un`, not a hardcoded name or `$USER`) to the Docker group. That group gives
root-equivalent privileges. Log out and back in to use the new membership.
No Docker group changes are made during preparation alone.

## SSH agent

Activation enables only the **user** `ssh-agent.service`. Shell configuration uses
its runtime socket if present and otherwise preserves an existing `SSH_AUTH_SOCK`.
Add the keys you want in an interactive terminal:

```bash
SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket" ssh-add ~/.ssh/your-key
```

`ssh-add.service` is available but is not enabled automatically. It uses OpenSSH's
standard default key names, not a fixed username or `~/.ssh/github`. Custom names
and passphrase prompts are best handled by interactive `ssh-add`.

## OpenCode over Tailscale

Traffic follows this path:

```text
Your signed-in Tailscale device
  -> https://<host>.<tailnet>.ts.net:443 (Tailscale Serve)
  -> http://127.0.0.1:49374 (authenticated OpenCode V2 shared server)
```

The server never binds to the LAN. Setup uses **Serve**, not public Funnel or
OpenCode's public OpenTunnel remote access. Provider credentials, configuration,
and chat sessions remain local and are reused. A server password is always required;
activation can replace the generated/existing password without changing provider credentials.
Access still permits commands as your Linux user: protect both the tailnet and
your OpenCode pairing links as carefully as shell access.

1. Install core tools and prepare the service from your regular shell. Omit
   `--core` if OpenCode V2 is already installed:

   ```bash
   bash install/install --core --service opencode-tailscale
   ```

   This installs the Arch package and checks that both `tailscale` and `tailscaled`
   are available. It does not start services or authenticate the node.
   Install Tailscale on your client devices and join the same tailnet. No auth keys
   or credentials belong in this repo.

2. Enable **MagicDNS** and **HTTPS Certificates** in the tailnet's
   [DNS settings](https://console.tailscale.com/admin/dns). Serve can also print a
   consent URL when prerequisites are missing. HTTPS certificates publish the
   machine's DNS name in public certificate-transparency logs, not the service itself.

3. **Outside an active OpenCode agent session**, activate:

   ```bash
   bash install/install --service opencode-tailscale --activate
   ```

   Activation first runs `sudo systemctl enable --now tailscaled.service`. If the
   client needs login or is disconnected, an interactive run then invokes
   `sudo tailscale up` without reset flags. Follow its browser sign-in link.
   An already-connected client is left signed in; device approval requirements
   are reported separately. OpenCode is not stopped until Tailscale is connected
   and its Serve configuration has passed the preflight.

   For unattended activation, authenticate beforehand from your terminal:

   ```bash
   sudo systemctl enable --now tailscaled.service
   sudo tailscale up
   tailscale status
   ```

   Setup will not start a blocking login flow without a terminal. The package
   installation, daemon startup, browser sign-in, and connectivity verification
   follow [Tailscale's Linux installation flow](https://tailscale.com/docs/install/linux),
   with service startup kept behind our explicit activation flag.

   After the Tailscale preflight, setup prompts for a new server password with hidden
   input and confirmation. Use at least 8 characters. Press Enter to keep OpenCode's
   generated/existing password. Input is validated before the OpenCode server is stopped.
   Password changes invalidate existing browser/app pairings; unchanged passwords are not reset.

   For unattended runs, supply `OPENCODE_PASSWORD` through your secret manager or
   process environment. An explicitly empty value is rejected. Without a terminal
   or that variable, setup preserves the generated/existing password. Preparation
   without `--activate` and dry runs never change the password or prompt for it.

   The password is saved using OpenCode's supported service commands in its private
   configuration, not this repository or the PATH environment file. Setup does not
   echo it, trace it with `bash -x`, or include it in its command output. However,
   OpenCode's setter accepts the password as a process argument, which can briefly
   be visible to local process inspection; consider that limitation on shared hosts.
   Do not put passwords in shell history, Git, or setup logs.

   This enables `tailscaled`, enables user lingering for boot/logout startup,
   transfers the shared OpenCode server to `opencode.service`, disables OpenTunnel
   remote access, verifies HTTP 401 without credentials and HTTP 200 for any newly
   supplied password, and creates a persistent private HTTPS proxy.
   Existing conflicting :443 Serve/Funnel
   configuration is rejected; unrelated ports are not reset or overwritten.

4. Use the private URL printed by the installer. Generate a short-lived one-time
   browser/app pairing link from the host:

   ```bash
   opencode pair --url https://your-host.your-tailnet.ts.net
   ```

   Do not paste pairing links into Git or public logs. For CLI clients, use
   `opencode --server https://your-host.your-tailnet.ts.net` with `OPENCODE_PASSWORD`
   set securely to your server password. Do not use the V1 password variable names.

The unit captures the preparing shell's PATH in `~/.config/dotfiles/opencode.env`
(mode 0600), so NVM-installed OpenCode and development tools work under systemd.
Re-run preparation and restart the unit after changing your NVM/tool installation.
Use systemd to manage the supervised server, rather than `opencode service restart`.

```bash
systemctl --user status opencode.service
journalctl --user -u opencode.service
sudo tailscale serve status
systemctl --user restart opencode.service
```

Tailnet access rules still apply. On a shared tailnet, restrict TCP 443 on this
host to your own identity/devices. Adding a narrow grant does not override an
existing allow-all rule; review the complete policy. OpenCode authentication
remains enabled as an additional layer. No public router ports need to be opened.

To remove only this endpoint (without resetting unrelated Tailscale services):

```bash
sudo tailscale serve --bg --https=443 http://127.0.0.1:49374 off
systemctl --user disable --now opencode.service
```

Lingering is account-wide; disable it only if no other user service needs it.
Stopping this unit does not prevent a later OpenCode CLI invocation from starting
its normal shared service again, but removing the Serve endpoint removes tailnet access.

## Project preview skill

`config/opencode/skills/tailscale-preview/` is an instruction-only OpenCode skill,
not another application launcher. During `bash install/install --core`, the
**Linking bundled OpenCode skills** step creates this directory symlink:

```text
~/.config/opencode/skills -> <checkout>/config/opencode/skills
```

No separate manual linking or service activation is required after core setup,
and installation does not start a preview.
As with other installer links, an existing conflicting skills directory is
preserved in a timestamped backup, not merged or deleted.

To install only this skill, without rerunning core setup or replacing an existing
skills directory, run from the repository root:

```bash
skills_dir="${XDG_CONFIG_HOME:-$HOME/.config}/opencode/skills"
mkdir -p -- "$skills_dir"
ln -sT -- "$PWD/config/opencode/skills/tailscale-preview" "$skills_dir/tailscale-preview"
```

If the destination already exists, inspect it instead of forcing replacement.
Then ask OpenCode, for example:

```text
@tailscale-preview Check whether this project's app is ready for a remote preview. Do not start anything.
@tailscale-preview Give me a private Tailscale preview of the app I am working on.
@tailscale-preview Show the status of this project's preview.
@tailscale-preview Stop only this project's preview.
```

The skill discovers the current project and device rather than hardcoding either.
It preserves existing dev commands, checks browser API URLs and server-side API
addressing, and proposes preparation with the Baas/LazyFinance reference PRs if an
Angular app is not ready. It does not create a special preview entrypoint, patch
Angular, disable SSR, or silently change project configuration.

Serving requires an already-connected Tailscale client, HTTPS/MagicDNS support,
permission to configure Serve, and the project's normal runtime/dependencies.
The skill uses an unused HTTPS port starting at 8443 and a loopback frontend;
OpenCode's 443/49374 endpoints and unrelated services are left alone. Access
still follows tailnet policy. Firebase domains, OAuth/cookies, generated links,
or application-level Origin checks may need separate setup.

Temporary foreground serving belongs to a managed job with a reported lifetime.
Persistent `--bg` serving requires explicit approval and remains configured until
stopped, even across reboots. The agent records ownership outside the checkout
and supplies a matching stop procedure; it never resets all Serve configuration.
Building/installing the skill does not publish apps or alter any live server.

## Additional desktop integrations

Mountain configuration is static and symlinked by the selected profile. The desktop
profile downloads only the pinned official GTK/icon assets when they are not cached.
Firefox profile discovery and GTK preference activation are handled in Bash.

The desktop profile also links the Docker-notification unit and script without
enabling it. Notifications need a graphical session and Docker access.
Opt in manually when the dependencies are available:

```bash
systemctl --user daemon-reload
systemctl --user enable --now docker-notify.service
```

## Validation

```bash
python3 -m unittest discover -s install/tests -v
```

Tests use dry runs, temporary homes, and mocked external commands. They do not
install packages, start services, authenticate devices, or restart your server.
