# Dotfiles

> *Please make my life easier.*

A reproducible Arch Linux development environment. Core setup is desktop-independent,
including for Arch on WSL. Hyprland and services are optional.

## Installation

Start with an initialized Arch installation, a normal user with `sudo` access, and Git.
Run the installer as that user, **not** as root or through `sudo`.

```bash
git clone https://github.com/ign9cio/dotfiles.git ~/projects/dotfiles
cd ~/projects/dotfiles

# Full CLI help; makes no changes.
bash install/install

# Preview, then install the desktop-independent environment.
bash install/install --core --dry-run
bash install/install --core
```

The checkout can live anywhere. Conflicting managed files, symlinks, and directories
are replaced directly, without backups.
Git identity and private keys are left alone. OpenCode
activation can set a server password; secrets stay outside this repository.
The first package installation performs a full Arch upgrade to avoid partial upgrades.

### Optional desktop

```bash
bash install/install --desktop
# Or select both profiles together:
bash install/install --core --desktop
```

Includes Hyprland, Fuji Bar, Kitty, Fuji Launcher, Fuji notifications, graphical apps, fonts, and wallpapers.
`--desktop` is independent of `--core`; it does not install core tools implicitly.

**Fuji Settings:** click the mountain at the top left of Fuji Bar or press
`Super+,` for Overview. Press `Super+Shift+T` to [choose a theme](install/README.md#fuji-themes).
Your choice stays on every workspace and display until you change it.
The theme grid is in **Settings → Appearance**.
See [how to add a theme](config/fuji/README.md).

**Performance:** press `Super+P` to toggle the [Fuji monitor](install/README.md#performance-monitor).

**Fuji Shell:** `fuji help` lists commands and `fuji session status` shows the
running services. Use `Print` to capture a region, `Super+Shift+V` for clipboard
history and `Super+Shift+L` to lock. See [desktop shortcuts](install/README.md#screenshots-and-clipboard).

**Notifications:** press `Super+N` for recent notifications and Do Not Disturb.

**[System controls](install/README.md#system-controls):** `Super+A` opens audio
and `Super+W` opens Network. Click the battery or clock for power and calendar.

### Optional services

```bash
# Prepare selected services, without starting or enabling them.
bash install/install --service docker --service ssh-agent

# Prepare every headless service. This does not select the desktop profile.
bash install/install --service all

# Explicitly enable/start selected services.
bash install/install --service docker --service ssh-agent --activate
```

Available services: `docker`, `ssh-agent`, and `opencode-tailscale`.
Selectors can be combined, and unselected services are never disabled or removed.
The OpenCode CLI is installed by `--core`; its optional service only configures
the server and Tailscale access, and requires the CLI to be installed already.
Activation requires systemd and a running user manager. See [the installer guide](install/README.md)
for WSL prerequisites, desktop integrations, and private OpenCode access over Tailscale.
On Arch, Tailscale uses the distribution package, just like its official installer.
Interactive activation starts `tailscaled` and runs `sudo tailscale up` when needed;
complete sign-in in your browser. Unattended runs require an existing connection.

### Project previews

The bundled OpenCode skill `tailscale-preview` shares the current project's app
through private Tailscale HTTPS using its existing development command. It checks
API routing and SSR readiness, proposes missing preparation before editing, and
leaves OpenCode's port 443 untouched. Core installation automatically symlinks the
skills directory. See [skill setup and usage](install/README.md#project-preview-skill).

## Components

- **Core:** Zsh, Starship, fzf, eza, Atuin, Neovim, Zellij, btop, Git tools, OpenCode, and Node/NPM tools.
- **Desktop:** Hyprland, Fuji Bar, Kitty, Fuji Launcher, Fuji notifications and shared desktop scripts.
- **Services:** Docker, SSH agent, and an authenticated OpenCode V2 server behind Tailscale Serve.

## Color scheme

The managed configurations use [Mountain's Fuji palette](https://github.com/mountain-theme/Mountain).
Official ports are used where compatible; other integrations use the same palette.
Configuration uses the normal installer profiles and symlinks.

Zellij uses the bundled [zjstatus v0.25.0](https://github.com/dj95/zjstatus/releases/tag/v0.25.0)
plugin, with the session name, mode, and tabs on the left.
On first use, Zellij asks for application-state and command-execution permissions.
No command widgets are configured.

## Repository structure

- `config/` — application configurations, linked individually into `~/.config/`.
- `config/systemd/` — user service units and their helper scripts.
- `install/install` — CLI entry point; no arguments displays help only.
- `install/core/` — core setup and package manifests.
- `install/lib/` — shared installation helpers.
- `install/desktop/` — desktop setup and package manifests.
- `install/services/` — optional service modules with prepare and activation phases.
