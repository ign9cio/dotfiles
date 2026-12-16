# Fuji workstation

Start with **minimal Arch Linux**. Use the official Arch image and choose
[archinstall](docs/installation/archinstall.md) or the [manual UEFI guide](docs/installation/manual.md).
Both routes end at a networked TTY with Git, sudo and a normal user. Configure
[graphics through Arch](docs/installation/graphics.md) before desktop setup.

```bash
git clone https://github.com/ign9cio/dotfiles.git
cd dotfiles
./install
```

Run as your normal user. Keep the checkout in place: applications link to
`config/`, and the [native desktop](fuji/README.md) builds from `fuji/`.
Setup upgrades Arch, installs Hyprland, Ly, Fuji, apps and development tools,
sets Zsh as your login shell and enables graphical login for the next boot.
Reboot and select **Hyprland** in Ly. The default theme is Sumi Fuji.

| Task | Command |
| --- | --- |
| Inspect the plan without changes | `./install --dry-run` |
| Terminal tools only (Arch, WSL or server) | `./install --headless` |
| Activate included services during setup | `./install --activate` or `./install --headless --activate` |
| Prepare and start one service | `./install --service docker --activate` |
| Show all switches | `./install --help` |

Both profiles install Docker, SSH agent and OpenCode over Tailscale. Only the
graphical profile includes Docker notifications. [Activation](docs/services/docker.md)
is explicit: it grants Docker access and can require Tailscale sign-in.

Rerun the same command after correcting a failure or moving the checkout.
Conflicting regular files and directories get timestamped backups. Managed
symlinks are retargeted. Existing Firefox profiles get preferences during full
setup; if Firefox creates its first profile later, rerun setup after closing it.

- [Profiles and prerequisites](docs/installation/profiles.md) · [Docker](docs/services/docker.md) · [SSH](docs/services/ssh.md) · [OpenCode](docs/services/opencode.md) · [Project preview skill](docs/services/opencode.md#project-preview-skill)
- [Desktop guide](docs/desktop/overview.md) · [Shortcuts](docs/desktop/shortcuts.md) · [Appearance](docs/desktop/appearance.md) · [Application integration](docs/desktop/apps.md) · [Theme authoring](docs/development/themes.md) · [Neovim](config/nvim/README.md)
- [Architecture and migration](docs/development/architecture.md) · [Development](docs/development/fuji.md) · [Configuration map](docs/development/configuration.md) · [Checks](docs/development/testing.md) · [VM lab](lab/README.md)
- [Task index](AGENTS.md) · [Repository skills](.agents/README.md)
