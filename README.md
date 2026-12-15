# Fuji & Workstation

One checkout, two entry points. **[Fuji](fuji/README.md)** is a native GTK
desktop for Arch Linux. **[Workstation](workstation/README.md)** is my
personal development environment. Only Fuji goes into the desktop package.

| I want to… | Run from the repository root |
| --- | --- |
| Install Fuji on Arch and enable graphical login | `./fuji/install --activate` |
| Develop Fuji directly from this checkout | `./fuji/install --dev --activate` |
| Add my personal dotfiles and apps | `./workstation/install` |
| Set up only my terminal and tools on Arch or WSL | `./workstation/install --headless` |

Run as a normal user with `sudo`. Append `--dry-run` to preview a command, or
`--help` for options. The first Pacman transaction includes a system upgrade.
Conflicting regular files and directories are saved next to their replacements
with a `.bak.<timestamp>` suffix.

## Start with Fuji

For a new machine with a blank UEFI drive, see the [Fuji Core installation
medium](fuji/iso/README.md). On an existing Arch installation:

```bash
git clone https://github.com/ign9cio/dotfiles.git
cd dotfiles
./fuji/install --dry-run
./fuji/install --activate
```

Reboot and choose **Hyprland** in Ly. `Super+,` opens Settings, `Super+T`
opens Kitty, `Super+F` launches Firefox and `Super+Shift+T` changes the theme.
The installed desktop runs from Pacman-owned files without the checkout.

For local development, choose `--dev` instead. If you used the old `config/`
layout, run `./fuji/install --dev --activate` and then the Workstation command
you need to update your links. See [developing Fuji](fuji/README.md#development)
and the [VM lab](fuji/lab/README.md).

## Add Workstation

Keep the checkout: personal configs are symlinked from `workstation/config/`.
Both modes include Zsh extensions, a developer prompt, Neovim, Zellij, Atuin,
htop with upstream defaults, and development tools. The full install also
adds desktop shortcuts, Discord, OpenCode Desktop and Firefox preferences.

```bash
./workstation/install
# Optional services can also be configured independently:
./workstation/install --service ssh-agent --activate
```

See [service setup](workstation/README.md#profiles-and-phases) and the
[project preview skill](workstation/README.md#project-preview-skill).
