# Fuji dotfiles

My Arch Linux setup. [Fuji](fuji/README.md) is a native C and GTK desktop
shell for Hyprland. The same installer sets up my terminal, editor and
development tools on desktop machines, servers and Arch on WSL.

| Sumi Fuji · Desktop | Last Train · Launcher |
| :---: | :---: |
| [![Fuji bar above Mount Fuji and a rose-colored sun](docs/screenshots/sumi-fuji.png)](docs/screenshots/sumi-fuji.png) | [![Application launcher with a gold accent over a train at dusk](docs/screenshots/last-train.png)](docs/screenshots/last-train.png) |
| **Still Garden · Appearance** | **Snowfall · Calendar** |
| [![Fuji Settings showing the theme gallery and a live preview of Still Garden](docs/screenshots/still-garden.png)](docs/screenshots/still-garden.png) | [![Calendar with lavender accents over a snowy garden](docs/screenshots/snowfall.png)](docs/screenshots/snowfall.png) |

Click a screenshot to see it full size. Press `Super+Shift+T` to [preview themes](docs/desktop/appearance.md).

## Getting started

The graphical setup currently targets **Arch Linux with Hyprland already installed**.
Choose **Fuji** at login. `Super+T` opens Kitty, `Super+S` the launcher and
`Super+,` Settings. The default theme is Sumi Fuji.

`./install` (desktop) and `./install --headless` both activate [Docker](docs/services/docker.md),
the [SSH agent](docs/services/ssh.md), [Tailscale SSH](docs/services/tailscale.md),
the [OpenCode server](docs/services/opencode.md) and [private HTTPS routes](docs/services/tailscale.md#manage-routes).
Bluetooth and Docker notifications are desktop-only. If setup exits with status 2, resolve the
reported issues and rerun the same profile. See `./install --help` for options.

## Find your way around

| Task | Guides |
| --- | --- |
| Ask OpenCode for help | [Everyday skills and example requests](docs/desktop/skills.md) |
| Change shortcuts or machine-specific settings | [Hyprland: Fuji → User → Host → Local](docs/development/hyprland.md) |
| Use Fuji | [Desktop](docs/desktop/overview.md) · [Shortcuts](docs/desktop/shortcuts.md) · [Appearance](docs/desktop/appearance.md) · [Applications](docs/desktop/apps.md) |
| Change dotfiles | [Configuration map](docs/development/configuration.md) · [Neovim](config/nvim/README.md) · [Project previews](docs/services/opencode.md#project-preview-skill) |
| Develop Fuji | [Startup and state](docs/development/architecture.md) · [Native clients](fuji/README.md#client-index) · [Development](docs/development/fuji.md) · [Themes](docs/development/themes.md) |
| Maintain setup | [Installer profiles](installer/profiles/) · [Package lists](installer/packages/) · [Tests](docs/development/testing.md) · [VM lab](installer/lab/README.md) |
