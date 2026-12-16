# Fuji dotfiles

My Arch Linux setup. [Fuji](fuji/README.md) is a native C and GTK desktop
shell for Hyprland. The same installer sets up my terminal, editor and
development tools on desktop machines, servers and Arch on WSL.

## Install

Start from a running Arch system with network access, Git and a regular
user who can run `sudo`. For a fresh machine, follow [archinstall](docs/installation/archinstall.md)
or the [manual UEFI guide](docs/installation/manual.md). Set up
[graphics drivers in Arch](docs/installation/graphics.md) before installing the desktop.

```sh
git clone https://github.com/ign9cio/dotfiles.git
cd dotfiles
```

Choose one command. Run it as your regular user. Add `--dry-run` to see
the package, link and service changes first.

| Command | Result |
| --- | --- |
| `./install` | Hyprland, Fuji, Ly, audio, desktop apps and everything in the headless profile |
| `./install --headless` | Zsh, Starship, Atuin, Neovim, Zellij, OpenCode CLI, development tools and shared services |

Both profiles upgrade Arch and set Zsh as your login shell. Keep the checkout
where you cloned it: files in your home directory link back to it.

**Desktop:** Reboot, select **Hyprland** in Ly and sign in. Press `Super+T`
for Kitty, `Super+S` for the launcher or `Super+,` for Settings. The default
theme is Sumi Fuji. **Headless:** Sign out and back in to start Zsh.

## Services

Both profiles prepare [Docker](docs/services/docker.md), the [SSH agent](docs/services/ssh.md)
and [OpenCode over Tailscale](docs/services/opencode.md). The desktop also
includes container notifications. Activate just what you need, for example:

```sh
./install --service ssh-agent --activate
```

See [profiles and activation](docs/installation/profiles.md) before enabling
everything. Docker activation grants root-equivalent access, and OpenCode
activation restarts the server and may require Tailscale sign-in.

## Find your way around

| Task | Guides |
| --- | --- |
| Use Fuji | [Desktop](docs/desktop/overview.md) · [Shortcuts](docs/desktop/shortcuts.md) · [Appearance](docs/desktop/appearance.md) · [Applications](docs/desktop/apps.md) |
| Change dotfiles | [Configuration map](docs/development/configuration.md) · [Neovim](config/nvim/README.md) · [Project previews](docs/services/opencode.md#project-preview-skill) |
| Develop Fuji | [Startup and state](docs/development/architecture.md) · [Native clients](fuji/README.md#client-index) · [Development](docs/development/fuji.md) · [Themes](docs/development/themes.md) |
| Maintain setup | [Installer profiles](installer/profiles/) · [Package lists](installer/packages/) · [Tests](docs/development/testing.md) · [VM lab](installer/lab/README.md) |
