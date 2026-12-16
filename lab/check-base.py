"""Boot a disposable copy without installation media and test the actual login."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

import desktop
from guest import boot

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("base", type=Path, help="read-only base image directory")
parser.add_argument("--checkout", type=Path, help="tracked source tar from git archive")
parser.add_argument("--headless", action="store_true", help="exercise the terminal profile only")
parser.add_argument("--screenshot", type=Path, help="save a PNG of the installed desktop")
args = parser.parse_args()
full = args.checkout is not None and not args.headless
if args.screenshot and not full:
    parser.error("--screenshot needs a full install")
if args.headless and not args.checkout:
    parser.error("--headless needs --checkout")
base = args.base.resolve(strict=True)
disk = base / "arch.qcow2"
password = (base / "password").read_bytes().strip()
if disk.stat().st_mode & 0o222:
    sys.exit("Expected a read-only base disk")

with tempfile.TemporaryDirectory(dir=base.parent) as directory:
    tmp = Path(directory)
    subprocess.run(["qemu-img", "create", "-f", "qcow2", "-F", "qcow2", "-b", disk,
                    "test.qcow2"], cwd=tmp, check=True)
    display = desktop.GRAPHICS.copy() if full else ["-display", "none"]
    if args.checkout:
        payload = tmp / "checkout.raw"
        with args.checkout.open("rb") as source, payload.open("wb") as disk:
            shutil.copyfileobj(source, disk)
            size = disk.tell()
            disk.truncate((size + 511) // 512 * 512)
        with args.checkout.open("rb") as source:
            digest = hashlib.file_digest(source, "sha256").hexdigest()
        display += ["-drive", "if=none,id=payload,file=checkout.raw,format=raw,readonly=on",
                    "-device", "virtio-blk-pci,drive=payload,serial=fuji-lab-payload"]
    with boot(tmp, password, display) as guest:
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
        if args.checkout:
            guest.run(f"sudo -n head -c {size} /dev/disk/by-id/virtio-fuji-lab-payload > checkout.tar; "
                      f"echo '{digest}  checkout.tar' | sha256sum -c -; "
                      "mkdir checkout; bsdtar -xf checkout.tar -C checkout; echo original > ~/.zshrc")
            profile = "--headless" if args.headless else ""
            for attempt in (1, 2):
                print(f"Running ./install {profile} (pass {attempt})", flush=True)
                guest.authenticate()
                guest.run(f"cd checkout; ./install {profile} </dev/null > ~/install.log 2>&1 || "
                          "{ tail -20 ~/install.log; exit 1; }; "
                          "test -L ~/.zshrc; backups=(~/.zshrc.bak.*); test ${#backups[@]} = 1; "
                          "grep -qx original ~/.zshrc.bak.*; "
                          "test -L ~/.config/nvim; pacman -Q zsh neovim zellij; "
                          "test -x ~/.local/bin/opencode; pacman -Q docker docker-compose lazydocker openssh tailscale; "
                          "for unit in ssh-agent ssh-add opencode; do test -f ~/.config/systemd/user/$unit.service; done; "
                          "test -s ~/.config/dotfiles/opencode.env", timeout=1800)
            if full:
                guest.run("pacman -Q firefox kitty ly hyprland; test ! -L ~/.config/fuji; "
                          "test -L ~/.local/share/fuji; systemctl is-enabled ly@tty1; "
                          "test -f ~/.config/systemd/user/docker-notify.service; "
                          "test \"$(~/.local/bin/fuji current)\" = 'sumi-fuji ac8a8c'; "
                          "test \"$(fc-match -f '%{family[0]}' sans-serif)\" = Inter")
            else:
                guest.run("test ! -e ~/.config/hypr; test ! -e ~/.local/bin/fuji; "
                          "test ! -L ~/.config/systemd/user/docker-notify.service; ! pacman -Q hyprland")
                print("Verified repeat headless setup and backup; desktop absent.")
        guest.send(b"sudo -n systemctl poweroff")
    if full:
        print("Booting installed desktop without the source disk…", flush=True)
        with boot(tmp, password, desktop.GRAPHICS) as guest:
            guest.expect(b"fuji-lab login:")
            guest.send(b"lab")
            guest.expect(b"Password:")
            guest.send(password)
            guest.expect("❯".encode())
            guest.send(b"exec /bin/bash --noprofile --norc")
            guest.expect(b"$ ")
            guest.shell()
            guest.authenticate()
            desktop.session(tmp, guest, args.screenshot)
            guest.send(b"sudo -n systemctl poweroff")
