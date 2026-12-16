# Fuji & Workstation

One checkout, two entry points. **[Fuji](fuji/README.md)** is a native GTK
desktop for Arch Linux. **[Workstation](workstation/README.md)** is my
personal development environment. Only Fuji goes into the desktop package.

**Changing the repository?** Start with the [task → file index](AGENTS.md).
It maps features to their implementation, extension instructions and checks.
The [skill index](.agents/README.md) pairs common requests with focused workflows.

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
[project preview skill](workstation/docs/opencode.md#project-preview-skill).

## Repository map

| Location | Responsibility |
| --- | --- |
| [fuji/shell](fuji/shell/README.md) | Native desktop clients, shared GTK code, assets and themes |
| [fuji/config](fuji/config/) | Hyprland, user units, toolkit and terminal defaults, command wrappers |
| [fuji/installer](fuji/installer/) · [fuji/packaging](fuji/packaging/) | Existing Arch system: install packages, set up a user, build the Pacman payload |
| [fuji/iso](fuji/iso/README.md) · [fuji/lab](fuji/lab/README.md) | Blank disk: guided installer, boot image and disposable VM checks |
| [workstation/config](workstation/docs/development.md#configuration-map) | Personal tools and per-machine extensions |
| [workstation/lib](workstation/lib/) · [packages](workstation/packages/) · [services](workstation/services/) | Profile setup, package lists and optional service modules |

Fuji is self-contained. Workstation reuses Fuji's [installer helpers](fuji/installer/common.sh)
and [base Zsh configuration](fuji/config/zsh/.zshrc), even on headless systems.
Keep both directories together. The headless path does not install the desktop.

## Verify changes

Run `make check-docs` for links, `make check-workstation` for personal setup,
`make check-fuji` for desktop setup, or `make check-shell` for native clients.
`make check` runs all four plus `make check-media` for simulated USB operations.
See the [test matrix](fuji/docs/testing.md) for
graphical sessions, packaging and installation media.
