# Changing Workstation

[Profiles and phases](../README.md#profiles-and-phases) · [Desktop](desktop.md) · [Services](services.md) · [Tests](../../fuji/docs/testing.md)

Start with [install](../install) for selection and order, [setup.sh](../lib/setup.sh)
for what gets linked, and [packages.sh](../lib/packages.sh) for yay and npm.
[Fuji's common.sh](../../fuji/installer/common.sh) supplies Pacman, manifest
parsing, dry runs, backups, user unit links and login shell changes. Changes
there need both installer suites.

## Add a tool

1. Choose the narrowest scope. Both profiles call `prepare_workstation`:
   use [pacman.txt](../packages/pacman.txt) for Arch, [yay.txt](../packages/yay.txt)
   for AUR or [npm.txt](../packages/npm.txt) for global CLI packages.
   `prepare_workstation_desktop` adds [desktop.txt](../packages/desktop.txt)
   only for full setup. A service-only dependency belongs in its module.
   Manifests take one package per line; `read_packages` strips `#` comments.
2. For a tool that needs defaults, put them under `workstation/config/`.
   In [setup.sh](../lib/setup.sh) add a `create_symlink` in the owning
   profile. Link individual files when the app stores local data alongside
   settings. Use the directory loop only when the checkout owns that directory.
   A package without defaults needs no link.
3. Compare `./workstation/install --headless --dry-run` and
   `./workstation/install --full --dry-run`. Assert profile membership
   in [test_installer.py](../tests/test_installer.py) and tool-specific
   behavior in [test_tools.py](../tests/test_tools.py). Run `make check-workstation`.

## Configuration map

| Change | Source and destination |
| --- | --- |
| Shell startup | `~/.zshrc` → [Workstation trampoline](../config/zsh/.zshrc) → [Fuji defaults](../../fuji/config/zsh/.zshrc) → [module list](../config/zsh/fuji.zsh) → local `~/.config/fuji-local/environment.zsh` → completion and Starship |
| Alias, environment or completion | [aliases.zsh](../config/zsh/modules/aliases.zsh), [env.zsh](../config/zsh/modules/env.zsh), [completions.zsh](../config/zsh/modules/completions.zsh). Register new modules in `fuji.zsh` in dependency order. |
| Project switching | [Zsh widget](../config/zsh/modules/sessionizer.zsh) invokes [sessionizer.sh](../config/zsh/sessionizer.sh) |
| Prompt, history, Markdown | [Starship](../config/starship/starship.toml) → `~/.config/starship.toml`, [Atuin](../config/atuin/config.toml) → `atuin/`, [Glow](../config/glow/) → individual files in `glow/` |
| Editor | [Neovim map](../config/nvim/README.md) → `~/.config/nvim/` |
| Terminal workspace | [Zellij keys and aliases](../config/zellij/config.kdl), [layouts](../config/zellij/layouts/), [colors](../config/zellij/themes/mountain.kdl) → `~/.config/zellij/` |
| CLI preferences | [OpenCode UI](../config/opencode/cli.json), [theme](../config/opencode/themes/mountain.json), [instructions](../config/opencode/AGENTS.md) and [skills](../config/opencode/skills/) are linked selectively. An existing skills directory gets per-skill links. |
| Personal Hyprland | [apps.lua](../config/hypr/apps.lua) in `~/.config/fuji-workstation/` loads [Kipp monitors](../config/hypr/kipp/monitors.lua) and [input](../config/hypr/kipp/input.lua) by hostname. [scratch](../config/hypr/scratch) handles the scratchpad. |
| Browser | `link_firefox_preferences` finds `prefs.js` in existing profiles. [user.js](../config/firefox/user.js) sets preferences, [userChrome.css](../config/firefox/userChrome.css) styles browser UI, [userContent.css](../config/firefox/userContent.css) scopes content rules. Test in [test_desktop.py](../tests/test_desktop.py). |

## Add an optional service

1. In [install](../install) update `SERVICES` in dependency order, the
   selector `case`, and `usage`. `--service all` and deduplication use that array.
2. Follow [ssh-agent.sh](../services/ssh-agent.sh). For `example-name`,
   `services/example-name.sh` defines `example_name_prepare` for packages
   and links, and `example_name_activate` for enablement and startup.
   Use `run_cmd` for mutations. Preparation must work without systemd.
3. Put user units in [config/systemd/user](../config/systemd/user/) and use
   `link_user_unit`. Activation reloads the user manager once before running
   the selected activation functions. The [Docker notification unit](../config/systemd/user/docker-notify.service)
   is an opt-in desktop integration, separate from [Docker Engine](../services/docker.sh).
4. Add mocked commands to [support.py](../tests/support.py) as needed.
   Exercise selection alone, repeated selectors, `all`, dry run and activation
   in [test_services.py](../tests/test_services.py). Update the profile table
   and [operations guide](services.md).

## Bundled Zellij plugins

The checkout supplies both binaries for offline startup. [config.kdl](../config/zellij/config.kdl)
binds `Ctrl+w` to Room and defines the `zjstatus` alias used by the normal
and swap layouts.

| File | Provenance | SHA-256 |
| --- | --- | --- |
| [room.wasm](../config/zellij/plugins/room.wasm) | Local rebuild in `b26e8d5` for `zellij-tile 0.45.0`, including a focus API adjustment. The exact upstream revision was not recorded. | `edc6fc7640d75850ab1d74cea58c62966f30ab36c47aced183ec6280e1d2eed1` |
| [zjstatus.wasm](../config/zellij/plugins/zjstatus.wasm) | [dj95/zjstatus v0.25.0](https://github.com/dj95/zjstatus/releases/tag/v0.25.0), [MIT notice](../config/zellij/plugins/zjstatus.LICENSE) | `282ceab219e56e1908c9fac33907241fe6c3e1ef7d85faab3e5f438cef87b8fe` |

For an update, record the source tag or commit, any local patches, Zellij
compatibility and license. Stage the replacement in a copy of the config
under a disposable home. Start a fresh session, switch layouts, check the
status line, use Room to switch sessions and test mouse scrolling. Older
plugins failed on newer mouse events. Replace the verified file, update its
notice and this table using `sha256sum workstation/config/zellij/plugins/*.wasm`.
