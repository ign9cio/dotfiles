# Test `./install` in a VM

The lab checks how `./install` behaves on a fresh Arch system in QEMU/KVM.
Each profile starts from a fresh copy-on-write disk backed by the same
read-only base. The installer runs inside the guest; it doesn't install
packages or change services on the host.

## Test the installer

Run from the repository root on the KVM host. [Create and verify the
base](#create-the-base) once before the first run.

```sh
./installer/lab/run --headless
./installer/lab/run --full
./installer/lab/run --all
```

With no mode specified, the runner uses `--full`. `--all` runs headless first,
then full, on separate disks. To save a PNG of Settings, add
`--screenshot "$HOME/fuji-lab/appearance.png"` to `--full` or `--all`. Choose
a new filename for each capture.

The runner tests `HEAD` by default; it does not include working-tree changes.
It attaches the source archive read-only and checks its SHA-256 in the guest.
To test the staged snapshot instead:

```sh
archive=$(mktemp --suffix=.tar)
git archive -o "$archive" "$(git write-tree)"
./installer/lab/run --all --checkout "$archive"
```

## What the lab checks

| Check | What the guest verifies |
| --- | --- |
| Both profiles | The installer can be run twice without making a second `.zshrc` backup. Defaults and developer tools are installed, Docker, the SSH agent, OpenCode and tailscaled are active, and the route CLI and skill are linked. Tailscale login and Serve are expected to remain pending. |
| Headless | No Hyprland, Fuji or Docker notifier |
| Full | Graphical packages and Docker notifier, then a reboot without the source disk, Fuji login via Ly before and after cleanup, wallpaper, audio with lab-provisioned PipeWire, Settings, Firefox, file chooser, screenshots and logout |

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
without running `./install`. The runner looks for the base at
`$HOME/fuji-lab/minimal` by default. If you created it elsewhere, pass
`--base DIR` to `./installer/lab/run`.
