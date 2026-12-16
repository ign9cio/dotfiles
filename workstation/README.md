# Workstation

My personal tools, dotfiles and optional services for Arch Linux. Keep the
whole checkout: both profiles use the shared shell defaults and installer
helpers in `fuji/`. The headless profile works on its own on Arch WSL, a
server or a remote development machine.

```bash
git clone https://github.com/ign9cio/dotfiles.git
cd dotfiles
./workstation/install --dry-run
./workstation/install             # full personal setup
# On a terminal-only machine, use this instead:
./workstation/install --headless
```

| Task | Guide |
| --- | --- |
| Add a tool, change a link or extend a profile | [Development map](docs/development.md) |
| Configure the editor or terminal workspace | [Neovim](config/nvim/README.md) · [Zellij plugins](docs/development.md#bundled-zellij-plugins) |
| Change personal bindings, Kipp or Firefox | [Desktop extensions](docs/desktop.md) |
| Operate optional services | [Docker and SSH](docs/services.md) · [OpenCode over Tailscale](docs/opencode.md) · [Project previews](docs/opencode.md#project-preview-skill) |

## Profiles and phases

| Selector | Packages and configuration |
| --- | --- |
| `--headless` | Zsh, Starship, Neovim, Zellij, Atuin, htop, OpenCode CLI and [development tools](packages/pacman.txt) |
| `--full` (default) | Everything in headless plus [desktop apps](packages/desktop.txt), personal Hyprland bindings and Firefox preferences |
| `--service docker` | Docker, Compose, and lazydocker |
| `--service ssh-agent` | OpenSSH and user agent units |
| `--service opencode-tailscale` | Tailscale and the shared server unit; requires the OpenCode CLI |
| `--service all` | All three headless services above, once each, in dependency order |

With only `--service` selectors, setup prepares **only** those services.
Choose `--headless` or `--full` explicitly to combine a profile with services.
Add `--activate` to enable and start the selected services. Use `--dry-run`
to print a plan without changing the machine.

```bash
./workstation/install --full --service all --dry-run
./workstation/install --service docker --activate
```

Managed settings are symlinks into [config/](config/). Rerunning setup
retargets links and saves conflicting regular files and directories alongside
them as `.bak.<timestamp>`. OpenCode credentials and server settings, Firefox
profiles and htop configuration stay local. The installer never writes htop settings.
No Git identity is set, no SSH keys are generated, and no unselected services are
stopped or removed. OpenCode activation explicitly restarts its selected server.
Use `systemctl` directly when you only need to start/stop an already configured service.

Zellij uses the bundled [zjstatus v0.25.0](https://github.com/dj95/zjstatus/releases/tag/v0.25.0)
plugin for session name, mode and tabs. On first use it requests application
state and command execution permissions. No command widgets are configured.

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
  system prefix. The shared Zsh defaults add `~/.local/bin` to `PATH`.
- OpenCode is pinned to the tested V2 version in [packages/npm.txt](packages/npm.txt). Arch/AUR
  manifests follow rolling repositories; this reproduces configuration, not a
  byte-for-byte OS image. Node/NPM dependency versions other than OpenCode are not locked.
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

## Validation

```bash
python3 -m unittest discover -s workstation/tests -v
```

Tests use dry runs, temporary homes, and mocked external commands. They do not
install packages, start services, authenticate devices, or restart your server.
