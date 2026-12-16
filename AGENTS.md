# Working in this checkout

Start with the row for the request. Read the linked section, then the source it
names. Paths in commands are relative to the repository root. Each project has
its own installer; **Workstation may depend on Fuji, never the reverse**.

| Request | Read first | Main entry point |
| --- | --- | --- |
| Understand the running desktop, startup or state | [Architecture](fuji/docs/architecture.md) | [CLI dispatch](fuji/shell/fuji.c) |
| Settings page, new preference, Appearance or font | [Settings recipes](fuji/docs/development.md#settings) | [Page registry](fuji/shell/panels/settings/settings.c) |
| Bar, notification, launcher, clipboard, panel, OSD, portal | [Client index](fuji/shell/README.md#client-index) | [Build targets](fuji/shell/Makefile) |
| Shortcut, autostart, monitor, Hyprland behavior | [Bindings and overrides](fuji/docs/development.md#shortcuts-and-hyprland) | [Module loader](fuji/config/hypr/hyprland.lua) |
| Theme, wallpaper, icon, Mountain palette | [Theme authoring](fuji/docs/themes.md) | [Catalog](fuji/shell/themes/catalog) |
| Core dependency, app default, user link, Pacman payload | [Shipping a file](fuji/docs/development.md#shipping-a-file) | [Setup](fuji/installer/desktop.sh), [package](fuji/packaging/PKGBUILD) |
| Boot image, graphical wizard, disk installation | [ISO file map](fuji/iso/README.md#file-map) | [Image builder](fuji/iso/build) |
| Prepare or verify a USB drive | [USB workflow](.agents/skills/fuji-usb/SKILL.md) | [Media helper](fuji/iso/media) |
| Personal tool, profile, Zsh, service, Firefox, Kipp | [Workstation map](workstation/docs/development.md) | [Profile setup](workstation/lib/setup.sh) |
| Neovim | [Editor map](workstation/config/nvim/README.md) | [Entry point](workstation/config/nvim/init.lua) |
| Verification, package smoke test or VM | [Test matrix](fuji/docs/testing.md) | [Root Makefile](Makefile), [VM lab](fuji/lab/README.md) |

## Skills

Use the relevant [repository skills](.agents/README.md) for investigation,
development, testing and deployment. Combine them when a task crosses subsystems.
If discovery is unavailable, read `.agents/skills/<name>/SKILL.md` directly.
Follow the linked project documentation for current paths and commands.

## Editing rules

- `fuji/config/` and `fuji/shell/` can be the **live** desktop. Workstation
  configs are also linked into the home directory. Edit the tracked source,
  keep generated files outside the checkout, and test in temporary homes.
  `make check-shell` builds separately; `fuji build` updates the user's cache.
  A full shell restart discards in-memory clipboard and notification history.
- Keep Core official-Arch-only, native and event-driven. Preserve offline
  packaged setup and the independent `--headless` Workstation path. Keep
  machine-specific settings out of Core. Never commit profiles, local overrides,
  private keys, credentials, package archives, VM disks or planning notes.
- When moving a deployed file, trace its reader, link destination, packaging
  allowlist, existing-user upgrade and tests. See the [path contract](fuji/docs/architecture.md#path-contract).
- Update the task map or recipe alongside new entry points. Use relative
  Markdown links to actual files and headings so `make check-docs` can verify
  them. Run the checks for your area; `make check` is the combined local suite.
