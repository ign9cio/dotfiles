# Dotfiles and installer modules

[Profiles](../../installer/profiles/) · [Desktop apps](../desktop/apps.md) · [Service activation](../../installer/services/) · [Tests](testing.md)

[install](../../install) dispatches to the [headless](../../installer/profiles/headless.sh)
and [full](../../installer/profiles/full.sh) profiles. The latter includes headless.
Shared [helpers](../../installer/lib) handle packages, links and service activation.
Each profile installs its official packages in one `pacman -Syu` transaction
before configuring applications and services. If service activation fails,
setup continues with independent services, lists pending ones, prints the profile
retry command and exits with status 2.

Arch owns desktop audio and Bluetooth setup. The full profile installs the
client libraries Fuji builds against, including `libpulse` and `libwireplumber`.

`./install --cleanup` runs separately. Preview it with `./install --cleanup --dry-run`.
After one confirmation it removes the listed packages, including the NetworkManager
applet and Advanced Network Configuration (`nm-connection-editor`), and stock
Hyprland login entries. It keeps Fuji, Hyprland and NetworkManager. Verify the
Fuji login first.
Package updates can restore the stock entries.

| Module | Responsibility |
| --- | --- |
| [cleanup.sh](../../installer/modules/cleanup.sh) | Explicit one-confirmation package and stock login cleanup |
| [terminal.sh](../../installer/modules/terminal.sh) | Login shell and shared dotfile links |
| [development.sh](../../installer/modules/development.sh) | AUR tools and npm CLIs |
| [session.sh](../../installer/modules/session.sh) | Hyprland approval, login entry, units, D-Bus and portals |
| [fuji.sh](../../installer/modules/fuji.sh) | Fuji build, fonts and resources |
| [appearance.sh](../../installer/modules/appearance.sh) | Mountain GTK and icon files, fonts and desktop preferences |
| [applications.sh](../../installer/modules/applications.sh) | Kitty and Firefox profile links |

## Add a tool

1. Choose a [manifest](../../installer/packages): `terminal.txt`, `development.txt`,
   `npm.txt` and `aur.txt` apply to both profiles. `fuji.txt` and
   `applications.txt` apply only to graphical machines.
2. Add defaults under `config/` and link them in the owning [module](../../installer/modules).
   Use individual links when applications also store private data in the directory.
   Check existing links first. Preserve profiles, identities, credentials,
   machine-local overrides and deliberately disabled units.
3. Compare `./install --headless --dry-run` and `./install --full --dry-run`.
   Cover repeat setup in temporary homes with [installer tests](../../installer/tests/test_installer.py).
   Mock activation in tests; never start live services to verify the installer.

## Configuration map

| Change | Source and destination |
| --- | --- |
| Shell startup | `~/.zshrc` → [Zsh defaults](../../config/zsh/.zshrc) → [module list](../../config/zsh/fuji.zsh) → local `~/.config/fuji-local/environment.zsh` → completion and Starship |
| Alias, environment or completion | [aliases.zsh](../../config/zsh/modules/aliases.zsh), [env.zsh](../../config/zsh/modules/env.zsh), [completions.zsh](../../config/zsh/modules/completions.zsh). Register new modules in `fuji.zsh` in dependency order. |
| Project switching | [Zsh widget](../../config/zsh/modules/sessionizer.zsh) invokes [sessionizer.sh](../../config/zsh/sessionizer.sh) |
| Prompt, history, Markdown | [Starship](../../config/starship/starship.toml) → `~/.config/starship.toml`, [Atuin](../../config/atuin/config.toml) → `atuin/`, [Glow](../../config/glow) → individual files in `glow/` |
| Editor | [Neovim map](../../config/nvim/README.md) → `~/.config/nvim/` |
| Terminal workspace | [Zellij keys and aliases](../../config/zellij/config.kdl), [layouts](../../config/zellij/layouts), [colors](../../config/zellij/themes/mountain.kdl) → `~/.config/zellij/` |
| CLI preferences | [OpenCode UI](../../config/opencode/cli.json), [theme](../../config/opencode/themes/mountain.json), [instructions](../../config/opencode/AGENTS.md) and [global utilities](../../config/opencode/skills) are linked selectively. [Machine skills](../../.agents/README.md) stay in the checkout. |
| Hyprland | [Hierarchy and override recipes](hyprland.md) for both logins. [scratch](../../config/hypr/scratch) handles the scratchpad. |
| Browser | `link_firefox_preferences` finds `prefs.js` in existing profiles. [user.js](../../config/firefox/user.js) sets preferences, [userChrome.css](../../config/firefox/userChrome.css) styles browser UI, [userContent.css](../../config/firefox/userContent.css) scopes content rules. Test in [test_applications.py](../../installer/tests/test_applications.py). |

## Add a service

For a persistent HTTPS proxy to an existing local server, follow the
[route guide](../services/tailscale.md#manage-routes). No installer edit is needed.
The [network](../../installer/services/tailscale.sh), [local server](../../installer/services/opencode.sh)
and [Serve](../../installer/services/tailscale-serve.sh) modules activate independently.

1. Add dependencies to the appropriate [package manifest](../../installer/packages/).
   In [profiles](../../installer/profiles) choose `SHARED_SERVICES` for both profiles
   or `GUI_SERVICES` for desktop only. Keep dependency order and update `usage`.
2. Follow [ssh-agent.sh](../../installer/services/ssh-agent.sh). For `example-name`,
   `installer/services/example-name.sh` defines `example_name_activate` for enablement
   and startup. Define `example_name_prepare` only for configuration and links.
   Use `run_cmd` for mutations. Preparation must work without systemd. For system
   services like Bluetooth, allow activation without a user manager in
   [systemd.sh](../../installer/lib/systemd.sh).
3. Put user units in [config/systemd/user](../../config/systemd/user) and use
   `link_user_unit`. Activation reloads the user manager once before running
   the selected activation functions. The [Docker notification unit](../../config/systemd/user/docker-notify.service)
   belongs to the full profile, separate from [Docker Engine](../../installer/services/docker.sh).
4. Add mocked commands to [support.py](../../installer/tests/support.py) as needed.
   Exercise both profiles, dry runs, activation and pending-service retries
   in [test_services.py](../../installer/tests/test_services.py). Update the [Docker](../services/docker.md) or [SSH](../services/ssh.md) guide.

## Bundled Zellij plugins

The checkout supplies both binaries for offline startup. [config.kdl](../../config/zellij/config.kdl)
binds `Ctrl+w` to Room and defines the `zjstatus` alias used by the normal
and swap layouts. On first use, `zjstatus` requests application state and
command execution permissions. The layouts use no command widgets.

| File | Provenance | SHA-256 |
| --- | --- | --- |
| [room.wasm](../../config/zellij/plugins/room.wasm) | Local rebuild in `b26e8d5` for `zellij-tile 0.45.0`, including a focus API adjustment. The exact upstream revision was not recorded. | `edc6fc7640d75850ab1d74cea58c62966f30ab36c47aced183ec6280e1d2eed1` |
| [zjstatus.wasm](../../config/zellij/plugins/zjstatus.wasm) | [dj95/zjstatus v0.25.0](https://github.com/dj95/zjstatus/releases/tag/v0.25.0), [MIT notice](../../config/zellij/plugins/zjstatus.LICENSE) | `282ceab219e56e1908c9fac33907241fe6c3e1ef7d85faab3e5f438cef87b8fe` |

For an update, record the source tag or commit, any local patches, Zellij
compatibility and license. Stage the replacement in a copy of the config
under a disposable home. Start a fresh session, switch layouts, check the
status line, use Room to switch sessions and test mouse scrolling. Older
plugins failed on newer mouse events. Replace the verified file, update its
notice and this table using `sha256sum config/zellij/plugins/*.wasm`.
