"""Boot the Fuji ISO, drive the GTK installer, then boot and test the installed system."""
import argparse
from pathlib import Path
import secrets
import subprocess
import tempfile
import time

import desktop
from guest import boot


def snapshot(tmp, destination):
    if not destination:
        return
    image = tmp / "screen.png"
    with desktop.monitor(tmp) as request:
        request("screendump", filename=str(image), format="png")
    with destination.open("xb") as output:
        output.write(image.read_bytes())


def install(tmp, guest, screenshots):
    guest.expect(b"fuji-live login:")
    guest.send(b"root")
    guest.expect(b"# ")
    guest.shell()
    guest.run("test -d /run/archiso; test -d /sys/firmware/efi; nm-online -t 45; "
              "timeout 45 bash -c 'until pgrep -x fuji-installer; do sleep 0.2; done'; "
              "test -b /dev/disk/by-id/virtio-fuji-lab-guard-part1; "
              "/usr/local/lib/fuji/install-system --disks >/run/lab-disks; "
              "grep -q 'fuji-lab-guard' /run/lab-disks; "
              "candidate=$(grep 'fuji-lab-root' /run/lab-disks | cut -d: -f1); "
              "test \"$candidate\" -ef /dev/disk/by-id/virtio-fuji-lab-root")
    # Give GTK a frame to map the window after the process starts.
    time.sleep(1)
    snapshot(tmp, screenshots and screenshots / "installer.png")
    print("Booted Cage and Fuji Installer. Selecting the blank disk by serial.", flush=True)

    def keys(*chords):
        desktop.keyboard(tmp, *chords)
        time.sleep(.35)  # allow popovers to map/unmap before typing

    keys("tab", "tab", "tab", "ret")
    keys(*"santiago", "ret")
    keys("alt+right", "alt+right")
    time.sleep(1)
    keys("ret")
    keys(*"root", "ret")
    keys("alt+right")
    password = guest.password.decode("ascii")
    keys(*"lab", "tab", "tab", *password, "tab", *password, "ret")
    snapshot(tmp, screenshots and screenshots / "review.png")
    keys("spc", "tab", "tab", "tab", "ret")
    keys("tab", *("shift+" + c for c in "erase"), "tab", "ret")
    guest.run("timeout 15 bash -c 'until test -s /run/fuji-install.log; do sleep 0.2; done'")
    print("Installing Arch and Fuji Core on the disposable disk…", flush=True)
    guest.run("flock -w 1200 /run/fuji-install.lock true; tail -20 /run/fuji-install.log; "
              "test -b /dev/disk/by-id/virtio-fuji-lab-root-part2; "
              "test -b /dev/disk/by-id/virtio-fuji-lab-guard-part1; "
              "mount -o ro /dev/disk/by-id/virtio-fuji-lab-root-part1 /mnt; "
              "test -s /mnt/EFI/BOOT/BOOTX64.EFI; "
              "test -s /mnt/loader/entries/fuji.conf; umount /mnt", timeout=1240)
    snapshot(tmp, screenshots and screenshots / "complete.png")
    guest.send(b"systemctl poweroff")


def verify(tmp, guest, screenshots):
    guest.expect(b"fuji login:")
    guest.send(b"lab")
    guest.expect(b"Password:")
    guest.send(guest.password)
    guest.expect("❯".encode())
    guest.send(b"exec /bin/bash --noprofile --norc")
    guest.expect(b"$ ")
    guest.shell()
    guest.authenticate()
    guest.run("test ! -d /run/archiso; test -d /sys/firmware/efi; "
              "test \"$(findmnt -n -o SOURCE /)\" -ef /dev/disk/by-id/virtio-fuji-lab-root-part2; "
              "test \"$(findmnt -n -o SOURCE /boot)\" -ef /dev/disk/by-id/virtio-fuji-lab-root-part1; "
              "test \"$(readlink /etc/localtime)\" = /usr/share/zoneinfo/America/Santiago; "
              "test \"$(readlink ~/.config/fuji)\" = /usr/share/fuji/shell; "
              "test \"$(gsettings get org.gnome.desktop.interface gtk-theme)\" = \"'Mountain'\"; "
              "pacman -Qk fuji-desktop; pacman -Q ly kitty firefox; "
              "systemctl is-system-running --wait; nm-online -t 30")
    print("Verified disk boot, account, sudo, time zone and packaged defaults.", flush=True)
    desktop.session(tmp, guest, screenshots and screenshots / "appearance.png",
                    desktop_image=screenshots and screenshots / "desktop.png")
    guest.send(b"sudo -n systemctl poweroff")


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("iso", type=Path)
parser.add_argument("--screenshots", type=Path, help="new directory for installer and desktop PNGs")
args = parser.parse_args()
iso = args.iso.resolve(strict=True)
if args.screenshots:
    args.screenshots.mkdir()
password = secrets.token_hex(20).encode()
# Request a local serial login through systemd's SMBIOS credential. This
# neither modifies the boot entries nor installs a test service on the ISO.
serial = ["-smbios", "type=11,value=io.systemd.credential:getty.ttys.serial=ttyS0"]
with tempfile.TemporaryDirectory(dir=iso.parent) as directory:
    tmp = Path(directory)
    subprocess.run(["qemu-img", "create", "-f", "qcow2", "test.qcow2", "24G"], cwd=tmp, check=True)
    # A second disk large enough to install to, but already partitioned.
    guard = tmp / "guard.raw"
    with guard.open("xb") as disk:
        disk.truncate(20 * 1024**3)
    subprocess.run(["sfdisk", "--quiet", guard], input=b"label: gpt\nsize=1GiB\n", check=True)
    partitions = subprocess.check_output(["sfdisk", "--dump", guard])
    devices = [*serial, "-display", "none", "-device", "virtio-vga", "-cdrom", str(iso),
               "-drive", "file=guard.raw,if=none,id=guard,format=raw",
               "-device", "virtio-blk-pci,drive=guard,serial=fuji-lab-guard"]
    with boot(tmp, password, devices) as console:
        install(tmp, console, args.screenshots)
    if partitions != subprocess.check_output(["sfdisk", "--dump", guard]):
        raise RuntimeError("Installation changed the partition table of the excluded drive")
    with boot(tmp, password, [*serial, *desktop.GRAPHICS]) as console:
        verify(tmp, console, args.screenshots)
