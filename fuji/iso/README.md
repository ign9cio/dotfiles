# Fuji Core installation medium

This x86-64 UEFI image boots straight into the native GTK installer under
Cage. The image contains the local `fuji-desktop` package. It downloads Arch
Linux and the package dependencies from Arch mirrors during installation.
The installed system uses Pacman and systemd-boot.

## File map

| Change | Start here | Also check |
| --- | --- | --- |
| Step order, validation, Back/Continue, progress | [ui/installer.c](ui/installer.c): `update_step`, `next`, `install`, `progress` | [ui/installer.h](ui/installer.h): `enum Step`, `Installer`; [ui/view.c](ui/view.c): `build_pages` |
| Artwork crop, sidebar, compact layout | [ui/view.c](ui/view.c): `draw_art`, `sidebar`, `resize` | [CSS](ui/installer.css), [GResource map](ui/resources.xml), [build-time theme](Makefile) |
| Language, layout, keyboard test, zone | [ui/region.c](ui/region.c) | [searchable picker](ui/picker.c) is shared with disk selection |
| Boot packages, ISO settings and permissions | [profile/packages.x86_64](profile/packages.x86_64), [profile/profiledef.sh](profile/profiledef.sh) | [build](build) stages the profile, loader entries and installed paths |
| tty1 startup, Cage, fallback | [live/live.bash](live/live.bash) | [terminal frontend](live/fuji-install-text) |
| Disk inventory, eligibility and GPT plans | [Shared planner](live/storage.py), [GTK controls](ui/storage.c) | [Terminal frontend](live/fuji-install-text), [image tests](tests/test_storage.py) |
| Formatting, account and bootloader | [live/install-system](live/install-system) | [UEFI test](../lab/check-iso.py) |

For a new step, update `enum Step`, titles, page and focus arrays, review
summary and navigation together. If a value reaches the backend, update both
frontends and backend validation. Review the VM's keyboard sequence when step
order or focus changes. The backend runs on the live medium; preview mode uses
sample data and stops at Review.

The [Core package manifest](../installer/packages.txt) controls the **installed**
system. The profile package list controls the **live** system. The image builder
receives two separate inputs: the Core package and the compiled GUI.

## Try the interface

Run from the checkout as a regular user on Arch. Building the installer needs
`base-devel`, `gtk3`, `libnm`, `libxkbcommon`, `icu` and `glib2`. Storage preview needs `python`. Install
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
from the [desktop catalog](../shell/themes/catalog). Pass the same `THEME` when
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
entry, keyring service and tty1 login. It selects [live packages](profile/packages.x86_64)
and copies the installer, its backend and the Core package. The checkout,
VM tools and personal configuration stay off the image. As on Arch's
installation medium, the live console has local root access.

The resulting `fuji-YYYY.MM.DD-x86_64.iso` is a hybrid image. Use an image
writer to write it to a USB drive, or [test the image in a disposable
VM](../lab/README.md#test-the-installation-medium).

## USB installation media

Run [media](media) on the Linux x86-64 computer holding the USB drive.
Use Python 3, util-linux and a terminal. No agent is required. Specify the
exact ISO or [build a fresh one](#build-the-image); the helper never looks
for images. This hybrid image goes on the **whole drive** without formatting.

```bash
./fuji/iso/media inspect
./fuji/iso/media plan "$ISO" "$DRIVE"
sudo ./fuji/iso/media prepare "$ISO" "$DRIVE" --sha256 "$HASH"
sudo ./fuji/iso/media eject "$DRIVE"
```

Set `ISO` to the chosen path and `DRIVE` to the exact `/dev/sdX:sequence`
token printed by `inspect`. Match model, capacity and serial. Compare the
plan digest to a trusted SHA-256 if available and set `HASH` to that digest.
A locally calculated digest pins the selected bytes, not their origin.
Inspect again if reconnected. `plan` and `inspect` are read-only.

**Preparing erases the destination.** Confirm at the terminal. Close apps
using the drive first. Only ordinary mounts under `/run/media/` and `/media/`
can be unmounted by the helper after confirmation. System mounts, active
swap, stacked devices and the image's own drive are ineligible. Write errors
or interruptions leave incomplete media; do not boot it. After flushing,
the helper compares exactly the image length against the source digest.
To check existing media without writing, run
`sudo ./fuji/iso/media verify "$ISO" "$DRIVE" --sha256 "$HASH"`.
Byte verification is separate from a [boot test](../lab/README.md#test-the-installation-medium).

To reuse the drive later, `sudo ./fuji/iso/media restore "$DRIVE"` requires
`dosfstools` and a separate confirmation. This **erases the installer**
and creates an empty whole-drive FAT32 filesystem (512-byte sectors,
512 MiB to below 2 TiB). It does not recover old files or securely erase
data. Eject the drive before unplugging it.

## Install

Boot **Fuji Core**. Use `Tab` and `Shift+Tab` to move, `Enter` to open or
choose, `Alt+Right` to continue, and `Esc` to close a list or go back.
`F2` opens a terminal. Type `exit` to return. `Super+Q` asks before exiting to the live
shell before installation.

1. **Language & region** — Search the system locales, XKB layouts and time
   zones. The test field uses the selected desktop keyboard layout. The
   installer and Ly use the US console layout.
2. **Network** — Ethernet connects automatically. **Configure network**
   opens NetworkManager’s `nmtui` for Wi-Fi or manual configuration.
3. **Storage** — Select an internal disk of at least 16 GiB and a
   [storage plan](#storage-plans). Check the model, capacity and serial.
4. **Account** — Set the computer name and a user with `sudo` access.
5. **Review** — Read the partition changes, check the confirmation box,
   then choose **Install Fuji**. Replacing a partition table, deleting a
   partition or formatting an existing root also requires typing `ERASE`.
   The backend rechecks the disk identity, eligibility and layout before writing.

After installation, restart without the medium and choose **Hyprland** in
Ly. The keyboard override is in `~/.config/fuji-local/input.lua`.
[Workstation](../../workstation/README.md) is optional and requires a
separate checkout after installation.

If Cage cannot create a graphics renderer, the live session retries with
Pixman software rendering. On a USB made from an earlier image, try
`WLR_RENDERER=pixman cage -s -- fuji-installer --live` at the live prompt.
This affects the live installer only.

For the terminal flow, select **Fuji Core (terminal)** at boot, or run
`fuji-install-text` from the live console. Both frontends call
[install-system](live/install-system). The terminal installer requires typing
`install` or `ERASE` as prompted. The live logs are `/run/fuji-install.log`
and `/run/fuji-cage.log`. The software retry logs to `/run/fuji-cage-pixman.log`.

## Storage plans

USB, removable, read-only, mounted and active stacked devices are unavailable.
The scanner reports available SMART health and recognizable EFI directories;
these are hints, not proof that a system boots. Back up important files first.
Undo resets staged edits only. Once installation starts, changes are not reversible.

- **Entire disk** replaces the partition table with GPT and creates a 1 GiB
  FAT32 `/boot` and a Linux root. All previous data on the drive is discarded.
- **Alongside** keeps every existing GPT partition in place. Select the amount
  of contiguous unallocated space in GiB, or use `0` for the largest gap.
  Fuji creates its own EFI partition and registers a firmware boot entry.
  Use the UEFI boot menu to select between systems. Partitions are never shrunk.
- **Manual** on GPT lets you keep or delete individual partitions, format an
  existing Linux partition as `/`, reuse an ext4 `/home` without formatting
  (choose a new username), or add boot files to an existing FAT EFI partition
  of at least 1 GiB with 768 MiB free and no conflicting loader files.
  Missing boot and root partitions are created automatically in one gap.
  New `/home` uses ext4. Terminal edits use partition numbers, e.g.
  `1=boot,3=home` to reuse both and leave other partitions untouched.

Linux needs about 15 GiB after allocating boot, home and swap. Choose ext4
or Btrfs (`@`, `@snapshots`, initial read-only root snapshot). Swap options
are zram, none, a 4 GiB file or a 4 GiB partition. LUKS2 protects root,
including its swap file, but not `/boot`. Use the US layout for the disk
passphrase. Separate home and swap partitions are unavailable for encrypted
layouts to avoid leaving user data or swap unencrypted.
