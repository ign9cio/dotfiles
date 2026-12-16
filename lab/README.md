# Arch installation lab

Run on an x86-64 KVM host with Bash, Python 3, OpenSSL, `bsdtar`, `qemu-img`,
`qemu-system-x86_64` and OVMF. Set `OVMF_DIR` if the `OVMF_*.4m.fd` files
are outside `/usr/share/edk2/x64`. Use a verified official Arch ISO.

```sh
bash lab/create-base.sh /path/to/archlinux-x86_64.iso "$HOME/fuji-lab/minimal"
python3 lab/check-base.py "$HOME/fuji-lab/minimal"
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

## Test the installer

From the root of the checkout under test, on the KVM host:

```sh
lab="$HOME/fuji-lab"
git archive -o "$lab/checkout.tar" HEAD
python3 lab/check-base.py "$lab/minimal" --checkout "$lab/checkout.tar" --headless
python3 lab/check-base.py "$lab/minimal" --checkout "$lab/checkout.tar" --screenshot "$lab/appearance.png"
```

Use a trusted tracked archive. For staged changes replace `HEAD` with
`"$(git write-tree)"`. The harness attaches the archive read-only, checks
its SHA-256 and unpacks it as `lab`. Each run uses a new overlay and invokes
`./install` twice. It checks that the original `.zshrc` survived, developer
tools and shared services were installed and headless setup skipped the desktop
and Docker notifications. Full setup also
boots without the source disk, signs into Ly and checks the wallpaper,
Hyprland services, audio, Settings, Firefox and the portal file chooser.
The optional screenshot must be a new path. The overlay is discarded on exit.

Allow network access to Arch mirrors, Mountain and npm. Use Python 3.11+,
four virtual CPUs and 6 GiB per VM. For full setup the host needs a working
EGL render node, `virtio-vga-gl` and `egl-headless` (Arch packages
`qemu-hw-display-virtio-vga-gl`, `qemu-hw-display-virtio-gpu-gl`,
`qemu-ui-egl-headless`). Virtual graphics do not test physical GPU drivers.
