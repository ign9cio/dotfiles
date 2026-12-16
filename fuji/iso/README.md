# Fuji Core installation medium

This x86-64 UEFI image boots straight into the native GTK installer under
Cage. The image contains the local `fuji-desktop` package. It downloads Arch
Linux and the package dependencies from Arch mirrors during installation.
The installed system uses Pacman and systemd-boot.

## Try the interface

Run from the checkout as a regular user on Arch. Building the installer needs
`base-devel`, `gtk3`, `libnm`, `libxkbcommon`, `icu` and `glib2`. Install
`inter-font`, `ttf-nerd-fonts-symbols` and `ttf-firacode-nerd` for the fonts.

```bash
make -C fuji/iso preview
```

Preview uses a simulated drive and sample account details. It ends at Review.
The native executable and embedded resources are built in
`${XDG_CACHE_HOME:-$HOME/.cache}/fuji/iso/`. They are separate from the
installed shell.

The installer defaults to **Sumi Fuji**. To try another wallpaper, accent
and matching logo, use `make -C fuji/iso THEME=offshore preview` with an ID
from the [desktop catalog](../shell/themes). Pass the same `THEME` when
building the installer for the ISO. The build embeds the default interface
font name (Inter) and uses fixed installer sizes. Desktop preferences are
independent, starting with First light on a new installation.

## Build the image

On an Arch build machine, install Archiso and the build dependencies for
both the installer and the [desktop package](../README.md#install-on-arch):

```bash
sudo pacman -Syu --needed archiso base-devel glib2 gtk3 gtk-update-icon-cache \
    gtk-layer-shell icu json-glib libdbusmenu-gtk3 libnm libpulse libsoup3 \
    libwireplumber libxkbcommon playerctl polkit upower wayland wayland-protocols
```

Build both artifacts from the same checkout. The last command requires a
**new** output directory with room for the Archiso work tree.

```bash
./fuji/packaging/build "$HOME/fuji-packages"
make -C fuji/iso
sudo ./fuji/iso/build "$HOME/fuji-packages/fuji-desktop.pkg.tar.zst" \
    "$HOME/fuji-images" "${XDG_CACHE_HOME:-$HOME/.cache}/fuji/iso/fuji-installer"
```

[build](build) stages a minimal profile using the installed Archiso UEFI
entry, keyring service and tty1 login. It selects [live packages](packages.x86_64)
and copies the installer, its backend and the Core package. The checkout,
VM tools and personal configuration stay off the image. As on Arch's
installation medium, the live console has local root access.

The resulting `fuji-YYYY.MM.DD-x86_64.iso` is a hybrid image. Use an image
writer to write it to a USB drive, or [test the image in a disposable
VM](../lab/README.md#test-the-installation-medium).

## Install

Boot **Fuji Core**. Use `Tab` and `Shift+Tab` to move, `Enter` to open or
choose, `Alt+Right` to continue, and `Esc` to close a list or go back.
`F2` opens a terminal. Type `exit` to return. `Super+Q` exits to the live
shell before installation.

1. **Language & region** — Search the system locales, XKB layouts and time
   zones. The test field uses the selected desktop keyboard layout. The
   installer and Ly use the US console layout.
2. **Network** — Ethernet connects automatically. **Configure network**
   opens NetworkManager’s `nmtui` for Wi-Fi or manual configuration.
3. **Storage** — Select a blank disk of at least 16 GiB. The installer
   skips read-only disks, partitions, mounted disks and disks with known
   signatures. It uses the entire drive: 1 GiB FAT32 EFI partition and
   the remainder as an unencrypted ext4 root filesystem.
4. **Account** — Set the computer name and a user with `sudo` access.
5. **Review** — Press `Space` to confirm the destination, then choose **Install Fuji**.
   The backend rechecks the disk identity and eligibility before partitioning.

After installation, restart without the medium and choose **Hyprland** in
Ly. The keyboard override is in `~/.config/fuji-local/input.lua`.
[Workstation](../../workstation/README.md) is optional and requires a
separate checkout after installation.

For the terminal flow, select **Fuji Core (terminal)** at boot, or run
`fuji-install-text` from the live console. Both frontends call
[install-system](install-system). The terminal installer requires typing
`install` at the final prompt. The live logs are `/run/fuji-install.log`
and `/run/fuji-cage.log`.
