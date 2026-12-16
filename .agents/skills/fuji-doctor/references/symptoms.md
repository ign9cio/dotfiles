# Targeted checks

Use one row first. Commands assume the affected user's session. For service
names see the [client index](../../../../fuji/README.md#client-index).

| Symptom | First evidence | Next distinction |
| --- | --- | --- |
| Login loop or blank screen | Check the configured greeter (e.g. `systemctl status ly@tty1.service` for Ly on tty1), `hyprctl configerrors`, `systemctl --user status fuji-session.target fuji-build.service` | Failed login, compositor config, environment publication or native build? Check [startup order](../../../../docs/development/architecture.md#from-login-to-a-settings-page). |
| Bar missing | `systemctl --user status fuji-session.target fuji-bar.service fuji-modes.service`, `hyprctl monitors` | The Fuji target starts the bar directly. Check the selected login, outputs and CSS loading. |
| Settings or panels missing | `busctl --user list --acquired` for `local.fuji.Panels`, unit journal | Test a second page; compare CLI ID, window registry, page builder and activation descriptor. |
| Old UI after edits | Resolve `~/.local/share/fuji`, inspect unit `MainPID` and `/proc/PID/exe` | Distinguish stale binary, an isolated check build, wrong checkout and cached assets. |
| Wallpaper or colors | `hyprctl hyprpaper listactive`, compare saved ID, catalog JPEG and cached snapshot | Missing file, invalid selection, publisher or subscriber? Check the Hyprpaper drop-in. |
| Missing glyphs | `fc-match 'Fuji Status'`, `fc-match 'Symbols Nerd Font'`, `fc-match sans-serif` | Inspect actual families returned, linked font and toolkit defaults; fallback is not a match. |
| Sound | `wpctl status`, `systemctl --user status pipewire pipewire-pulse wireplumber` | Check default node and mute before comparing PulseAudio compatibility and Settings controls. |
| Wi-Fi | `nmcli device status`, `nmcli radio`, `systemctl status NetworkManager` | Is the device missing, disabled, disconnected or only absent in Settings? |
| Bluetooth | `bluetoothctl show`, `systemctl status bluetooth` | Compare adapter power and availability to the panel's BlueZ subscriptions. |
| Clipboard | `wayland-info` if present for `ext_data_control_manager_v1`, clipboard unit journal | Test benign text only with permission. Sensitive offers and oversized items are [intentionally skipped](../../../../fuji/README.md#clipboard). |
| File dialogs | `systemctl --user status xdg-desktop-portal.service xdg-desktop-portal-fuji.service` | Compare broker routing and backend ownership. An idle on-demand service alone isn't a failure. Test a portal-aware app. |
| CPU or memory | `systemctl --user show UNIT -p MainPID -p MemoryCurrent -p CPUUsageNSec -p NRestarts` | Compare deltas over equal idle and active intervals. Check duplicate subscriptions, hidden-window sampling, retained images or restart loops. |
