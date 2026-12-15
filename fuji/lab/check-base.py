"""Boot a disposable copy without installation media and test the actual login."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile

import desktop
from guest import boot

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("base", type=Path, help="read-only base image directory")
parser.add_argument("--desktop", type=Path, help="also install and exercise a Fuji Pacman package")
parser.add_argument("--screenshot", type=Path, help="save a PNG of the installed desktop")
args = parser.parse_args()
if args.screenshot and not args.desktop:
    parser.error("--screenshot needs --desktop")
base = args.base.resolve(strict=True)
disk = base / "arch.qcow2"
password = (base / "password").read_bytes().strip()
if disk.stat().st_mode & 0o222:
    sys.exit("Expected a read-only base disk")

with tempfile.TemporaryDirectory(dir=base.parent) as directory:
    tmp = Path(directory)
    subprocess.run(["qemu-img", "create", "-f", "qcow2", "-F", "qcow2", "-b", disk,
                    "test.qcow2"], cwd=tmp, check=True)
    display = desktop.devices(tmp, args.desktop) if args.desktop else ["-display", "none"]
    with boot(tmp, password, display, 6144 if args.desktop else 4096) as guest:
        guest.expect(b"fuji-lab login:")
        guest.send(b"lab")
        guest.expect(b"Password:")
        guest.send(password)
        guest.expect(b"$ ")
        guest.shell()
        guest.authenticate()
        guest.run('sudo -n true; test -d /sys/firmware/efi; '
                  'test "$(findmnt -n -o SOURCE /)" -ef /dev/disk/by-id/virtio-fuji-lab-root-part2; '
                  'test "$(findmnt -n -o SOURCE /boot)" -ef /dev/disk/by-id/virtio-fuji-lab-root-part1; '
                  'test "$(systemd-detect-virt)" = kvm; '
                  'systemctl is-active NetworkManager; nm-online -t 30; '
                  'curl -fsS --max-time 20 https://archlinux.org/ -o /dev/null; '
                  'systemctl is-system-running --wait; pacman -Q linux git sudo; '
                  'if pacman -Qq hyprland; then exit 1; fi')
        print("Verified UEFI, disk boot, lab login, sudo, network, HTTPS and healthy systemd.")
        if args.desktop:
            desktop.check(tmp, guest, args.desktop, args.screenshot)
        guest.send(b"sudo -n systemctl poweroff")
