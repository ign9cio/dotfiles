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

## Docker

Activation enables the **system** Docker service and adds the actual invoking user
(`id -un`, not a hardcoded name or `$USER`) to the Docker group. That group gives
root-equivalent privileges. Log out and back in to use the new membership.
No Docker group changes are made during preparation alone.

## SSH agent

Activation enables only the **user** `ssh-agent.service`. Shell configuration uses
its runtime socket if present and otherwise preserves an existing `SSH_AUTH_SOCK`.
Add the keys you want in an interactive terminal:

```bash
SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket" ssh-add ~/.ssh/your-key
```

`ssh-add.service` is available but is not enabled automatically. It uses OpenSSH's
standard default key names, not a fixed username or `~/.ssh/github`. Custom names
and passphrase prompts are best handled by interactive `ssh-add`.

## OpenCode over Tailscale

Traffic follows this path:

```text
Your signed-in Tailscale device
  -> https://<host>.<tailnet>.ts.net:443 (Tailscale Serve)
  -> http://127.0.0.1:49374 (authenticated OpenCode V2 shared server)
```

The server never binds to the LAN. Setup uses **Serve**, not public Funnel or
OpenCode's public OpenTunnel remote access. Provider credentials, configuration,
and chat sessions remain local and are reused. A server password is always required;
activation can replace the generated/existing password without changing provider credentials.
Access still permits commands as your Linux user: protect both the tailnet and
your OpenCode pairing links as carefully as shell access.

1. Install the CLI tools and prepare the service from your regular shell. Omit
   `--headless` if OpenCode V2 is already installed:

   ```bash
   ./workstation/install --headless --service opencode-tailscale
   ```

   This installs the Arch package and checks that both `tailscale` and `tailscaled`
   are available. It does not start services or authenticate the node.
   Install Tailscale on your client devices and join the same tailnet. No auth keys
   or credentials belong in this repo.

2. Enable **MagicDNS** and **HTTPS Certificates** in the tailnet's
   [DNS settings](https://console.tailscale.com/admin/dns). Serve can also print a
   consent URL when prerequisites are missing. HTTPS certificates publish the
   machine's DNS name in public certificate-transparency logs, not the service itself.

3. **Outside an active OpenCode agent session**, activate:

   ```bash
   ./workstation/install --service opencode-tailscale --activate
   ```

   Activation first runs `sudo systemctl enable --now tailscaled.service`. If the
   client needs login or is disconnected, an interactive run then invokes
   `sudo tailscale up` without reset flags. Follow its browser sign-in link.
   An already-connected client is left signed in; device approval requirements
   are reported separately. OpenCode is not stopped until Tailscale is connected
   and its Serve configuration has passed the preflight.

   For unattended activation, authenticate beforehand from your terminal:

   ```bash
   sudo systemctl enable --now tailscaled.service
   sudo tailscale up
   tailscale status
   ```

   Setup will not start a blocking login flow without a terminal. The package
   installation, daemon startup, browser sign-in, and connectivity verification
   follow [Tailscale's Linux installation flow](https://tailscale.com/docs/install/linux),
   with service startup kept behind our explicit activation flag.

   After the Tailscale preflight, setup prompts for a new server password with hidden
   input and confirmation. Use at least 8 characters. Press Enter to keep OpenCode's
   generated/existing password. Input is validated before the OpenCode server is stopped.
   Password changes invalidate existing browser/app pairings; unchanged passwords are not reset.

   For unattended runs, supply `OPENCODE_PASSWORD` through your secret manager or
   process environment. An explicitly empty value is rejected. Without a terminal
   or that variable, setup preserves the generated/existing password. Preparation
   without `--activate` and dry runs never change the password or prompt for it.

   The password is saved using OpenCode's supported service commands in its private
   configuration, not this repository or the PATH environment file. Setup does not
   echo it, trace it with `bash -x`, or include it in its command output. However,
   OpenCode's setter accepts the password as a process argument, which can briefly
   be visible to local process inspection; consider that limitation on shared hosts.
   Do not put passwords in shell history, Git, or setup logs.

   This enables `tailscaled`, enables user lingering for boot/logout startup,
   transfers the shared OpenCode server to `opencode.service`, disables OpenTunnel
   remote access, verifies HTTP 401 without credentials and HTTP 200 for any newly
   supplied password, and creates a persistent private HTTPS proxy.
   Existing conflicting :443 Serve/Funnel
   configuration is rejected; unrelated ports are not reset or overwritten.

4. Use the private URL printed by the installer. Generate a short-lived one-time
   browser/app pairing link from the host:

   ```bash
   opencode pair --url https://your-host.your-tailnet.ts.net
   ```

   Do not paste pairing links into Git or public logs. For CLI clients, use
   `opencode --server https://your-host.your-tailnet.ts.net` with `OPENCODE_PASSWORD`
   set securely to your server password. Do not use the V1 password variable names.

The unit captures the preparing shell's PATH in `~/.config/dotfiles/opencode.env`
(mode 0600), so NVM-installed OpenCode and development tools work under systemd.
Re-run preparation and restart the unit after changing your NVM/tool installation.
Use systemd to manage the supervised server, rather than `opencode service restart`.

```bash
systemctl --user status opencode.service
journalctl --user -u opencode.service
sudo tailscale serve status
systemctl --user restart opencode.service
```

Tailnet access rules still apply. On a shared tailnet, restrict TCP 443 on this
host to your own identity/devices. Adding a narrow grant does not override an
existing allow-all rule; review the complete policy. OpenCode authentication
remains enabled as an additional layer. No public router ports need to be opened.

To remove only this endpoint (without resetting unrelated Tailscale services):

```bash
sudo tailscale serve --bg --https=443 http://127.0.0.1:49374 off
systemctl --user disable --now opencode.service
```

Lingering is account-wide; disable it only if no other user service needs it.
Stopping this unit does not prevent a later OpenCode CLI invocation from starting
its normal shared service again, but removing the Serve endpoint removes tailnet access.

## Project preview skill

`config/opencode/skills/tailscale-preview/` is an instruction-only OpenCode skill.
Both profiles link the bundled skills with this directory symlink on a fresh account:

```text
~/.config/opencode/skills -> <checkout>/workstation/config/opencode/skills
```

If `skills` is already a local directory, the installer links each bundled
skill inside it so other skills remain available. Installation does not start a preview.

To install only this skill, without rerunning setup or replacing an existing
skills directory, run from the repository root:

```bash
skills_dir="${XDG_CONFIG_HOME:-$HOME/.config}/opencode/skills"
mkdir -p -- "$skills_dir"
ln -sT -- "$PWD/workstation/config/opencode/skills/tailscale-preview" "$skills_dir/tailscale-preview"
```

If the destination already exists, inspect it instead of forcing replacement.
Then ask OpenCode, for example:

```text
@tailscale-preview Check whether this project's app is ready for a remote preview. Do not start anything.
@tailscale-preview Give me a private Tailscale preview of the app I am working on.
@tailscale-preview Show the status of this project's preview.
@tailscale-preview Stop only this project's preview.
```

The skill discovers the current project and device rather than hardcoding either.
It preserves existing dev commands, checks browser API URLs and server-side API
addressing, and proposes preparation with the Baas/LazyFinance reference PRs if an
Angular app is not ready. It does not create a special preview entrypoint, patch
Angular, disable SSR, or silently change project configuration.

Serving requires an already-connected Tailscale client, HTTPS/MagicDNS support,
permission to configure Serve, and the project's normal runtime/dependencies.
The skill uses an unused HTTPS port starting at 8443 and a loopback frontend;
OpenCode's 443/49374 endpoints and unrelated services are left alone. Access
still follows tailnet policy. Firebase domains, OAuth/cookies, generated links,
or application-level Origin checks may need separate setup.

Temporary foreground serving belongs to a managed job with a reported lifetime.
Persistent `--bg` serving requires explicit approval and remains configured until
stopped, even across reboots. The agent records ownership outside the checkout
and supplies a matching stop procedure; it never resets all Serve configuration.
Building/installing the skill does not publish apps or alter any live server.

## Additional desktop integrations

Install [Fuji](../fuji/README.md) separately for the graphical desktop.
The full profile links `~/.config/fuji-workstation` to [config/hypr/](config/hypr/).
Fuji reads personal shortcuts, the scratchpad and workspace assignments from
there, then applies `~/.config/fuji-local/` overrides. Only the machine called
`kipp` loads the [Kipp display and input settings](config/hypr/kipp/).

Run Firefox once to create a profile before full setup. The installer links
`user.js` and Mountain stylesheets into existing profiles. Restart Firefox
to pick up changes. If the profile was created later, rerun full setup.

Full setup also links the Docker-notification unit and script without
enabling it. Notifications need a graphical session and Docker access.
Opt in manually when the dependencies are available:

```bash
systemctl --user daemon-reload
systemctl --user enable --now docker-notify.service
```

## Validation

```bash
python3 -m unittest discover -s workstation/tests -v
```

Tests use dry runs, temporary homes, and mocked external commands. They do not
install packages, start services, authenticate devices, or restart your server.
