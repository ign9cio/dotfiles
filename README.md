# Fuji dotfiles

My Arch Linux setup. [Fuji](fuji/README.md) is a native C and GTK desktop
shell for Hyprland. The same installer sets up my terminal, editor and
development tools on desktop machines, servers and Arch on WSL.

| Sumi Fuji | Last Train |
| :---: | :---: |
| [![Fuji bar above Mount Fuji and a rose-colored sun](docs/screenshots/sumi-fuji.png)](docs/screenshots/sumi-fuji.png) | [![Appearance settings with the Last Train theme selected](docs/screenshots/last-train.png)](docs/screenshots/last-train.png) |
| **Still Garden** | **Snowfall** |
| [![Engawa lock screen with the clock and password field below Still Garden](docs/screenshots/still-garden.png)](docs/screenshots/still-garden.png) | [![Fuji resource monitor showing CPU and GPU graphs over a snowy garden](docs/screenshots/snowfall.png)](docs/screenshots/snowfall.png) |

## Install on an existing Arch system

Run from the checkout as your normal user. Arch setup handles storage, the
bootloader and drivers. For the desktop profile, have Hyprland and a graphical
login working first. Fuji uses the audio and Bluetooth services configured
in Arch.

| Command | What it sets up |
| --- | --- |
| `./install` | Fuji, desktop apps, Docker notifications and the terminal setup |
| `./install --headless` | Terminal and development tools for servers, terminal-only machines and Arch on WSL with systemd |

Add `--dry-run` to preview either profile. Both set up
[Docker](docs/services/docker.md), the [SSH agent](docs/services/ssh.md)
(requires OpenSSH), [Tailscale SSH](docs/services/tailscale.md), the
[OpenCode server](docs/services/opencode.md) and
[private HTTPS routes](docs/services/tailscale.md#manage-routes). If activation
is incomplete (exit status 2), resolve the reported issues and rerun the same
profile. See `./install --help` for all options.

After a desktop install, choose **Fuji** at login. `Super+T` opens Kitty,
`Super+S` the launcher and `Super+,` Settings. Once the Fuji login works,
you can preview optional stock desktop cleanup with `./install --cleanup --dry-run`.

## Find your way around

| Task | Guides |
| --- | --- |
| Ask OpenCode for help | [Everyday skills and example requests](docs/desktop/skills.md) |
| Change shortcuts or machine-specific settings | [Hyprland: Fuji → User → Host → Local](docs/development/hyprland.md) |
| Use Fuji | [Desktop](docs/desktop/overview.md) · [Shortcuts](docs/desktop/shortcuts.md) · [Appearance](docs/desktop/appearance.md) · [Applications](docs/desktop/apps.md) |
| Change dotfiles | [Configuration map](docs/development/configuration.md) · [Neovim](config/nvim/README.md) · [Project previews](docs/services/opencode.md#project-preview-skill) |
| Develop Fuji | [Startup and state](docs/development/architecture.md) · [Native clients](fuji/README.md#client-index) · [Development](docs/development/fuji.md) · [Themes](docs/development/themes.md) |
| Maintain setup | [Installer profiles](installer/profiles/) · [Package lists](installer/packages/) · [Tests](docs/development/testing.md) |
