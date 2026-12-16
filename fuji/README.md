# Fuji

Fuji is a keyboard-first Hyprland desktop with a native C/GTK shell.
The desktop includes Ly, Firefox, Kitty, Zsh and Starship, the Mountain
palette, Inter for the interface and FiraCode Nerd Font for the terminal.
Symbols Nerd Font and Fuji Status provide icons. Noto, emoji, CJK and
Liberation fonts cover international text and common web fonts.

For a blank UEFI drive, the [Fuji Core ISO](iso/README.md) boots a native
GTK installer with a terminal fallback. Preview the guided flow with
`make -C fuji/iso preview` from the repository root.

| I want to… | Guide |
| --- | --- |
| Use the desktop | [Appearance and controls](docs/desktop.md), [screenshots](docs/desktop.md#screenshots-and-clipboard), [session](docs/desktop.md#desktop-session) |
| Find the file behind a feature | [Architecture and runtime paths](docs/architecture.md), [native client index](shell/README.md#client-index) |
| Add a page, shortcut, client or dependency | [Development recipes](docs/development.md) |
| Create a wallpaper or modify a palette | [Theme authoring](docs/themes.md) |
| Verify a change | [Test matrix](docs/testing.md), [VM lab](lab/README.md) |

## Install on Arch

Run the following from the repository root as a normal user with `sudo`:

```bash
./fuji/install --dry-run
./fuji/install --activate
```

The installer performs an Arch upgrade, installs the [dependencies](installer/packages.txt)
and build tools, then builds and installs the local `fuji-desktop` package.
`--activate` enables Ly on tty1, NetworkManager, Bluetooth and the bar for
your next session. Reboot and choose **Hyprland** in Ly. Without that flag,
the installer only prepares the desktop.

Pacman owns `/usr/bin/fuji`, the clients under `/usr/lib/fuji/` and the
defaults in `/usr/share/fuji/`. `fuji-setup --activate` links these defaults
for an additional user. Existing shell and prompt configs take precedence.
Other conflicting regular files and directories are moved to timestamped
backups. The package includes a shared, checksum-verified copy of Mountain’s
GTK and icon themes. User setup works offline.
Settings, caches and session data stay in the user's home and runtime directory.

To build a standalone payload, use an Arch build host with `base-devel`,
`wayland-protocols`, `gtk-update-icon-cache` and the libraries used by the
[shell Makefile](shell/Makefile). The build downloads and verifies the two
Mountain ports. Applications, fonts and Ly are only needed on the target.

```bash
./fuji/packaging/build "$HOME/fuji-packages"
```

The [package recipe](packaging/PKGBUILD) selects runtime files from this
directory only. The checkout, compiler, test suite and [VM lab](lab/README.md)
are unnecessary on the target machine. Install `fuji-desktop.pkg.tar.zst`
with `sudo pacman -U`, then run `fuji-setup --activate` as the desktop user.
The [graphical VM check](lab/README.md#test-the-packaged-desktop) exercises
this installation without a source checkout in the guest.

## Development

Use this mode to work directly on the running desktop:

```bash
./fuji/install --dev --activate
fuji build
fuji session restart fuji-bar
```

`~/.config/fuji` points to [shell/](shell/) and the desktop links point
into [config/](config/). The build cache lives in `~/.cache/fuji/build`.
The first development install downloads the same pinned Mountain themes.
For shared code, press `Super+Ctrl+Shift+R` to build and restart Fuji Shell. See the
[shell guide](shell/README.md) for client lifetimes and the
[development recipes](docs/development.md) for targeted rebuilds.

Hyprland detects connected displays. Add optional `monitors.lua`, `input.lua`
or `keybinds.lua` under `~/.config/fuji-local/` to override the defaults
after any user extensions. The same directory can contain `environment.zsh`,
loaded before completion and prompt initialization.

```bash
make check-fuji check-shell
```
