# Test `./install` in a VM

The lab runs the repository installer twice on a disposable Arch system.
Each profile gets a fresh copy-on-write disk. The base stays read-only.

## Test the installer

Run from the repository root on the KVM host. [Create the base](#create-the-base)
once before the first run.

```sh
./installer/lab/run --headless
./installer/lab/run --full --screenshot "$HOME/fuji-lab/appearance.png"
./installer/lab/run --all
```

`--all` runs headless first, then full. Omit `--screenshot` unless you want
a PNG of Settings. Choose a new filename for each capture.

The runner archives `HEAD`, attaches the archive read-only and checks its
SHA-256 in the guest. To test staged changes instead:

```sh
archive=$(mktemp --suffix=.tar)
git archive -o "$archive" "$(git write-tree)"
./installer/lab/run --all --checkout "$archive"
```

| Check | What the guest verifies |
| --- | --- |
| Both profiles | Two runs with Tailscale login and Serve pending, route CLI and skill linked, one backup of the original `.zshrc`, linked defaults, developer tools and Docker, SSH agent, OpenCode and tailscaled active |
| Headless | No Hyprland, Fuji or Docker notifier |
| Full | Graphical packages, PipeWire audio, BlueZ tools, Bluetooth enablement and Docker notifier, then a reboot without the source disk, Fuji login via Ly before and after cleanup, wallpaper, audio, Settings, Firefox, file chooser, screenshots and logout |

Both guests install OpenSSH as a prerequisite for testing SSH-agent activation.
The full guest also installs Hyprland, Ly and stock desktop apps before
running the installer. No guest joins a tailnet. Virtual graphics
cannot confirm that a physical GPU driver works.

## Create the base

Use an x86-64 KVM host with Python 3.11+, Bash, Git, OpenSSL, `bsdtar`,
`qemu-img`, `qemu-system-x86_64` and OVMF. Set `OVMF_DIR` if the
`OVMF_*.4m.fd` files are outside `/usr/share/edk2/x64`. Allow four virtual
CPUs, 6 GiB of memory and network access to Arch mirrors, npm and GitHub.

Graphical checks require an EGL render node, `virtio-vga-gl` and
`egl-headless`. On Arch install `qemu-hw-display-virtio-vga-gl`,
`qemu-hw-display-virtio-gpu-gl` and `qemu-ui-egl-headless`.

Download and verify the [official Arch installation image](https://archlinux.org/download/).
Pass its path and a **new** output directory to the base creator:

```sh
bash installer/lab/base/create.sh /path/to/archlinux-x86_64.iso "$HOME/fuji-lab/minimal"
./installer/lab/run --base-only
```

[create.sh](base/create.sh) boots a guest with a blank 24 GiB virtual disk.
[provision.sh](base/provision.sh) runs **inside that guest only**. It installs
minimal Arch with systemd-boot, NetworkManager, Git and sudo. Keep `arch.qcow2`,
`install.log` and the private guest `password` outside the repository.

`--base-only` checks UEFI disk boot, login, sudo, networking and system health
without running `./install`. For a different base directory, pass `--base DIR`
to `./installer/lab/run`.
