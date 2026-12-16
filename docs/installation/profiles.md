# Running the installer

Run [`./install`](../../install) from the checkout in a normal Arch login
session. You need Bash, Pacman, Git, network access and `sudo`. Full setup
and service activation also need systemd and a running user manager.

## Profiles and phases

| What gets installed | `--headless` | `--full` (default) |
| --- | :---: | :---: |
| [Terminal tools](../../installer/packages/terminal.txt), Zsh defaults and prompt | Yes | Yes |
| [Development tools](../../installer/packages/development.txt), Neovim and [npm CLIs](../../installer/packages/npm.txt) | Yes | Yes |
| Docker Engine, Compose and lazydocker | Yes | Yes |
| OpenSSH, SSH agent and OpenCode over Tailscale | Yes | Yes |
| [Hyprland, Ly, audio, Firefox and Kitty](../../installer/packages/desktop.txt) | — | Yes |
| [Fuji](../../fuji/README.md), [fonts and libraries](../../installer/packages/fuji.txt) | — | Yes |
| [Discord and OpenCode Desktop](../../installer/packages/applications.txt) | — | Yes |
| Docker desktop notifications | — | Yes |

The [full profile](../../installer/profiles/full.sh) builds Fuji, runs the
[headless profile](../../installer/profiles/headless.sh) and adds graphical
apps. Full setup enables NetworkManager, Bluetooth, Ly on tty1 and Fuji Bar
for the next login. Reboot and select Hyprland in Ly.

## Service activation

Preparation installs packages and links service files. `--activate` also
runs the selected services' activation steps. It is independent of desktop
login setup.

| Command | Effect |
| --- | --- |
| `./install --headless --dry-run` | Print the headless plan without making changes |
| `./install --service docker` | Prepare Docker alone |
| `./install --service docker --service ssh-agent --activate` | Prepare and activate those two services only |
| `./install --full --service ssh-agent --activate` | Install the full profile and activate only the SSH agent among its services |
| `./install --headless --activate` | Install headless and activate all shared services |
| `./install --activate` | Install the full profile and activate all four services |

`--service all` selects the three shared services, even with `--full`.
`docker-notify` requires a graphical session and cannot be combined with
`--headless`. A service-only command skips profile setup, so
`opencode-tailscale` needs an existing OpenCode V2 CLI.

Read the activation steps for [Docker and notifications](../services/docker.md),
[SSH](../services/ssh.md) and [OpenCode](../services/opencode.md). Use
`systemctl` for routine starts and stops after setup.

## Packages and local files

The first Pacman transaction runs a system upgrade. Later transactions in
the same run install missing packages with `--needed`. The installer builds
`yay` as your user only if the [AUR list](../../installer/packages/aur.txt)
has entries and `yay` is missing. npm installs into `~/.local`; Zsh adds
`~/.local/bin` to `PATH`.

Rerun the same profile after moving the checkout, changing dependencies or
fixing a failed step. The installer retargets managed symlinks and moves
conflicting files or directories to `<name>.bak.<timestamp>` beside the
original. It leaves Git identity, SSH keys and unselected services alone.
Running headless on a desktop does not uninstall graphical packages.

See the [configuration map](../development/configuration.md) for linked
files and [application setup](../desktop/apps.md) for Firefox profiles.

## Arch on WSL

`./install --headless` works without a graphical session or user manager.
To activate services, enable systemd in `/etc/wsl.conf` if needed:

```ini
[boot]
systemd=true
```

Run `wsl --shutdown` from Windows, reopen Arch and check that
`systemctl --user status` can reach the user manager. Services are
unavailable while the distro is stopped or Windows is asleep.
