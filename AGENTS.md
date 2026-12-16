# Working in this checkout

Start with the row for the request. Read the linked section, then the source it
names. Paths in commands are relative to the repository root. Arch owns storage, boot and graphics. The root installer runs after Arch boots.

| Request | Read first | Main entry point |
| --- | --- | --- |
| Understand the running desktop, startup or state | [Architecture](docs/development/architecture.md) | [CLI dispatch](fuji/src/main.c) |
| Settings page, new preference, Appearance or font | [Settings recipes](docs/development/fuji.md#settings) | [Page registry](fuji/src/panels/settings/settings.c) |
| Bar, notification, launcher, clipboard, panel, OSD, portal | [Client index](fuji/README.md#client-index) | [Build targets](fuji/Makefile) |
| Shortcut, autostart, monitor, Hyprland behavior | [Bindings and overrides](docs/development/fuji.md#shortcuts-and-hyprland) | [Module loader](config/hypr/hyprland.lua) |
| Theme, wallpaper, icon, Mountain palette | [Theme authoring](docs/development/themes.md) | [Catalog](fuji/resources/catalog) |
| Installation, managed links or dependencies | [Profiles](docs/installation/profiles.md) and [link contract](docs/development/architecture.md#path-contract) | [Installer](install), [helpers](installer/lib) |
| Minimal Arch setup | [archinstall](docs/installation/archinstall.md) or [manual](docs/installation/manual.md) | [Graphics](docs/installation/graphics.md) |
| Personal tool, profile, Zsh, service, Firefox, Kipp | [Workstation map](docs/development/configuration.md) | [Profile setup](installer/modules/terminal.sh) |
| Neovim | [Editor map](config/nvim/README.md) | [Entry point](config/nvim/init.lua) |
| Verification, installer checks or VM | [Test matrix](docs/development/testing.md) | [Installer tests](installer/tests), [Fuji Makefile](fuji/Makefile), [VM lab](lab/README.md) |

## Skills

Use the relevant [repository skills](.agents/README.md) for investigation,
development, testing and deployment. Combine them when a task crosses subsystems.
If discovery is unavailable, read `.agents/skills/<name>/SKILL.md` directly.
Follow the linked project documentation for current paths and commands.

## Editing rules

- `config/` and `fuji/` can be the **live** desktop. Workstation
  configs are also linked into the home directory. Edit the tracked source,
  keep generated files outside the checkout, and test in temporary homes.
  `make -C fuji OUT="$(mktemp -d)" check` builds separately; `fuji build` updates the user's cache.
  A full shell restart discards in-memory clipboard and notification history.
- Keep Fuji native and event-driven. Preserve the independent `--headless` path. Keep
  machine-specific settings out of Core. Never commit profiles, local overrides,
  private keys, credentials, package archives, VM disks or planning notes.
- When moving a deployed file, trace its reader, link destination, existing-user upgrade and tests. See the [path contract](docs/development/architecture.md#path-contract).
- Update the task map or recipe alongside new entry points. Use relative
  Markdown links to actual files and headings. Run the checks for your area;
  Use the component checks in [testing](docs/development/testing.md).
