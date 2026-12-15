# Arch installation lab

Run on an x86-64 KVM host with Bash, Python 3, OpenSSL, `bsdtar`, `qemu-img`,
`qemu-system-x86_64` and OVMF. Set `OVMF_DIR` if the `OVMF_*.4m.fd` files
are outside `/usr/share/edk2/x64`. Use a verified official Arch ISO.

```sh
bash fuji/lab/create-base.sh /path/to/archlinux-x86_64.iso "$HOME/fuji-lab/minimal"
python3 fuji/lab/check-base.py "$HOME/fuji-lab/minimal"
```

The first command requires a new output directory. It boots the ISO's kernel
and initramfs under UEFI, attaches the ISO read-only and passes a guest script
via QEMU firmware configuration. `install-base.sh` is **guest-only**. It
partitions a new blank 24 GiB virtual disk and installs Arch with `pacstrap`,
systemd-boot, NetworkManager, Git and sudo. Packages come from current Arch
mirrors. The ISO determines the installation environment, not package versions.

The output directory contains `install.log`, the read-only `arch.qcow2` base
and a private random `password` for the guest's `lab` account. Keep these
outside the repository. Clones share this password. There is no SSH server
or forwarded port. The desktop installer supplies Hyprland, Fuji and Firefox.

The second command boots a temporary copy-on-write overlay with fresh UEFI
variables and no ISO. It tests serial login, sudo, disk boot, network access
and system health, then discards the overlay. Keep the base in place while
any overlays depend on it.

## Test the packaged desktop

Build on Arch with the [Fuji build dependencies](../README.md#install-on-arch).
On the KVM host use Python 3.11 or newer, QEMU with `virtio-vga-gl` and
`egl-headless`, and a working EGL render node. On Arch the display modules
come from `qemu-hw-display-virtio-vga-gl`, `qemu-hw-display-virtio-gpu-gl`
and `qemu-ui-egl-headless`. The guest uses four vCPUs and 6 GiB RAM.

```sh
./fuji/packaging/build "$HOME/fuji-packages"
python3 fuji/lab/check-base.py "$HOME/fuji-lab/minimal" \
    --desktop "$HOME/fuji-packages/fuji-desktop.pkg.tar.zst" \
    --screenshot "$HOME/fuji-lab/appearance.png"
```

`--desktop` attaches only the package on a separate read-only VirtIO disk.
The checker verifies the copied bytes, upgrades Arch and installs the package
with Pacman. It disables guest networking for two runs of `fuji-setup`, then
restores networking and signs in through Ly. It checks Hyprland, Hyprpaper,
the user services, Inter, Settings and Firefox’s file picker. The optional
`--screenshot` path must be new. Only the PNG survives the test.

Plain VirtIO VGA can boot Hyprland yet leave Hyprpaper without usable GBM
buffers. The graphical check uses VirGL and captures the Wayland output
inside the guest, so it also works with a headless host.
On WSL2, if the host Mesa driver crashes on EGL shutdown, prefix the
graphical check with `GALLIUM_DRIVER=softpipe` to use software rendering.

## Test the installation medium

Use the same graphical KVM host, plus `sfdisk` from `util-linux`. Place
the [Fuji ISO](../iso/README.md) in a writable directory with space for
temporary disks. The test does not use the minimal Arch base.

```bash
python3 fuji/lab/check-iso.py /path/to/fuji.iso \
    --screenshots "$HOME/fuji-lab/iso-screens"
```

The first boot uses UEFI, the actual ISO boot menu, a new 24 GiB disk and
a second, already partitioned disk. The check verifies only the blank disk
is offered, drives the GTK steps through QEMU keyboard input and checks the
EFI files and the other disk’s original partition table.
The second boot uses only the installed disk, fresh UEFI variables
and VirGL. It tests the new account, selected time zone, sudo, Ly and the
same desktop checks as `--desktop`. A systemd SMBIOS credential requests a
serial console for each boot. The guest password is generated for the test.
If supplied, `--screenshots` must name a new directory. It receives
`installer.png`, `review.png`, `complete.png`, `desktop.png` and
`appearance.png` as the test reaches each stage. The disposable disks
are removed even if a check fails.
