# Working in this checkout

Read the guide for the task, then its source. Run commands from the repository
root. `./install` runs on a booted Arch system with storage, boot and graphics
configured through Arch.

| Request | Read first | Main entry point |
| --- | --- | --- |
| Understand the running desktop, startup or state | [Architecture](docs/development/architecture.md) | [CLI dispatch](fuji/src/main.c) |
| Settings page, new preference, Appearance or font | [Settings recipes](docs/development/fuji.md#settings) | [Page registry](fuji/src/panels/settings/settings.c) |
| Bar, notification, launcher, clipboard, panel, OSD, portal | [Client index](fuji/README.md#client-index) | [Build targets](fuji/Makefile) |
| Shortcut, autostart, monitor, Hyprland behavior | [Hyprland hierarchy](docs/development/hyprland.md) | [Fuji](fuji/hypr/hyprland.lua) → [User](config/hypr/hyprland.lua) → Host → Local |
| Theme, wallpaper, icon, Mountain palette | [Theme authoring](docs/development/themes.md) | [Catalog](fuji/resources/catalog) |
| Installation, managed links or dependencies | [Profiles](installer/profiles/) and [link contract](docs/development/architecture.md#path-contract) | [Installer](install), [helpers](installer/lib) |
| Zsh, application defaults, services, Kipp | [Configuration map](docs/development/configuration.md) | [Setup modules](installer/modules/), [services](installer/services/) |
| Persistent private HTTPS routes | [Route guide](docs/services/tailscale.md) · [Installed skill](config/opencode/skills/tailscale-routes/SKILL.md) | [Manifest](config/tailscale/routes.conf) · [CLI](bin/tailscale-routes) |
| Neovim | [Editor map](config/nvim/README.md) | [Entry point](config/nvim/init.lua) |
| Verification, installer checks or VM | [Test matrix](docs/development/testing.md) | [Installer tests](installer/tests), [Fuji Makefile](fuji/Makefile), [VM lab](installer/lab/README.md) |

## Skills

Use the relevant [repository skills](.agents/README.md) for investigation,
development, testing and deployment. Combine them when a task crosses subsystems.
If discovery is unavailable, read `.agents/skills/<name>/SKILL.md` directly.
For managed app settings, [dotfiles-config](config/opencode/skills/dotfiles-config/SKILL.md)
is bundled with OpenCode and can also be read directly before installation.
Follow the linked project documentation for current paths and commands.

## Editing rules

- Files in `config/` and `fuji/` can be linked into the **live** session.
  Edit the tracked source,
  keep generated files outside the checkout, and test in temporary homes.
  `make -C fuji OUT="$(mktemp -d)" check` builds separately; `fuji build` updates the user's cache.
  A full shell restart discards in-memory clipboard and notification history.
- Keep Fuji native and event-driven. Preserve the independent `--headless` path.
  Scope machine settings by hostname. Never commit browser profiles, local overrides,
  private keys, credentials, package archives, VM disks or planning notes.
- When moving a deployed file, trace its reader, link destination, existing-user upgrade and tests. See the [path contract](docs/development/architecture.md#path-contract).
- Update the task map or recipe alongside new entry points. Use relative
  Markdown links to actual files and headings. Run the relevant
  [component checks](docs/development/testing.md).
