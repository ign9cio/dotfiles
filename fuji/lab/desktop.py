"""Optional graphical smoke test for a clean Arch overlay. No guest SSH or checkout."""
import base64
from contextlib import contextmanager
import hashlib
import json
import re
import shutil
import socket
import time

GRAPHICS = ["-display", "egl-headless", "-device", "virtio-vga-gl"]


def devices(tmp, package):
    # VirtIO exposes whole sectors. Check the unpadded bytes in the guest.
    with package.open("rb") as source, (tmp / "package.raw").open("wb") as disk:
        shutil.copyfileobj(source, disk)
        size = disk.tell()
        disk.truncate((size + 511) // 512 * 512)
    return [*GRAPHICS,
            "-drive", "if=none,id=payload,file=package.raw,format=raw,readonly=on",
            "-device", "virtio-blk-pci,drive=payload,serial=fuji-lab-payload"]


@contextmanager
def monitor(tmp):
    with socket.socket(socket.AF_UNIX) as qmp:
        qmp.settimeout(10)
        qmp.connect(str(tmp / "qmp.sock"))
        with qmp.makefile("rb") as replies:
            def request(command, **arguments):
                qmp.sendall(json.dumps({"execute": command, "arguments": arguments}).encode() + b"\n")
                while True:
                    message = json.loads(replies.readline())
                    if "error" in message:
                        raise RuntimeError(message["error"]["desc"])
                    if "return" in message:
                        return

            request("qmp_capabilities")
            yield request


def keyboard(tmp, *keys):
    with monitor(tmp) as request:
        for chord in keys:
            codes = [{"type": "qcode", "data": key} for key in chord.split("+")]
            request("send-key", keys=codes, **{"hold-time": 35})
            time.sleep(0.08)


def check(tmp, guest, package, screenshot):
    run = guest.run
    with package.open("rb") as disk:
        digest = hashlib.file_digest(disk, "sha256").hexdigest()
    run(f"sudo -n head -c {package.stat().st_size} /dev/disk/by-id/virtio-fuji-lab-payload > fuji.pkg.tar.zst; "
        f"echo '{digest}  fuji.pkg.tar.zst' | sha256sum -c -")
    print("Installing desktop package and Arch dependencies…", flush=True)
    run("sudo -n pacman -Syu --noconfirm --noprogressbar && "
        "sudo -n pacman -U --noconfirm --noprogressbar ./fuji.pkg.tar.zst", timeout=1200)
    guest.authenticate()
    run("pacman -Qk fuji-desktop; pacman -Q firefox kitty ly hyprland; "
        "test ! -e /usr/share/fuji/shell/Makefile; "
        "test -z \"$(pacman -Qq | grep -Ex 'gcc|neovim|htop|discord|opencode-desktop')\"; "
        "sudo -n nmcli networking off; fuji-setup --activate; fuji-setup --activate; "
        "test \"$(readlink ~/.config/fuji)\" = /usr/share/fuji/shell; "
        "test \"$(fc-match -f '%{family[0]}' sans-serif)\" = Inter; "
        "test \"$(fuji current)\" = 'first-light ac8a8c'; sudo -n nmcli networking on; "
        "systemctl --user start pipewire.socket pipewire-pulse.socket; "
        "sudo -n systemctl start ly@tty1", timeout=180)
    print("Verified repeat offline setup. Logging in through Ly…", flush=True)
    session(tmp, guest, screenshot)


def capture(guest, destination):
    # VirGL presents Wayland buffers that QMP can't always read.
    result = guest.run("sleep 0.5; echo BEGINPNG; grim - | base64 -w0; echo ENDPNG")
    png = base64.b64decode(result.split(b"BEGINPNG")[1].split(b"ENDPNG")[0].strip(), validate=True)
    if not png.startswith(b"\x89PNG\r\n\x1a\n"):
        raise RuntimeError("Invalid screenshot")
    with destination.open("xb") as output:
        output.write(png)


def session(tmp, guest, screenshot, *, desktop_image=None):
    run, password = guest.run, guest.password

    def wait_for(condition):
        try:
            run(f"deadline=$((SECONDS + 60)); until ( {condition} ) >/dev/null 2>&1; do "
                "if (( SECONDS >= deadline )); then "
                "systemctl --user --failed --no-pager; "
                "if test -n \"$HYPRLAND_INSTANCE_SIGNATURE\"; then "
                "hyprctl -j clients | jq -c 'map([.class,.title])'; "
                "hyprctl -j activewindow | jq -c '[.class,.title]'; else "
                "loginctl list-sessions --no-legend; sudo -n tail -5 /var/log/ly.log; "
                "test ! -f ~/.local/state/ly-session.log || tail -4 ~/.local/state/ly-session.log; "
                "systemctl --user is-active hyprland-session.target fuji-bar; fi; "
                "exit 1; fi; sleep 0.25; done")
        except (RuntimeError, TimeoutError) as error:
            raise TimeoutError(f"Guest did not satisfy: {condition}") from error

    def window(name):
        return f"""hyprctl -j activewindow | jq -e '.class == "{name}"'"""

    if not re.fullmatch(rb"[0-9a-f]{40}", password):
        raise ValueError("Expected a lab-generated hex password")
    wait_for("test \"$(cat /sys/class/tty/tty0/active)\" = tty1 && "
             "sudo -n env LC_ALL=C grep -aq 'Hyprland.*< *lab *>.*password' /dev/vcs1")
    keyboard(tmp, "down", *password.decode("ascii"), "ret")
    wait_for("systemctl --user is-active --quiet fuji-bar.service")
    guest.send(b"export $(systemctl --user show-environment | grep -E '^(WAYLAND_DISPLAY|HYPRLAND_INSTANCE_SIGNATURE)=')")
    guest.expect(guest.prompt)
    wait_for("hyprctl hyprpaper listactive | grep -q /usr/share/fuji/shell/themes/wallpapers/first-light.jpg")
    # Both audio servers are socket-activated; connect a real client before
    # checking the services, particularly on a VM with no sound card.
    wait_for("pactl info && wpctl status && systemctl --user is-active wireplumber")
    if desktop_image:
        capture(guest, desktop_image)
    run("test -z \"$(hyprctl configerrors)\"; fuji session restart fuji-bar; "
        "for unit in fuji-{bar,panels,launcher,notifications,clipboard,idle,osd,auth,battery} "
        "pipewire pipewire-pulse wireplumber; do echo \"$unit\"; systemctl --user is-active \"$unit\"; done")
    keyboard(tmp, "meta_l+shift+t")
    wait_for(window("fuji-controls"))
    if screenshot:
        capture(guest, screenshot)
    keyboard(tmp, "esc")
    # Wait for a known local page to render. A newly mapped Firefox window
    # can still be processing first-run setup and ignore keyboard shortcuts.
    run("""echo '<title>Fuji lab</title><input type="file">' > picker.html; """
        """hyprctl dispatch 'hl.dsp.exec_cmd("firefox --new-window file:///home/lab/picker.html")'""")
    wait_for("""hyprctl -j activewindow | jq -e '.class == "firefox" and (.title | contains("Fuji lab"))'""")
    keyboard(tmp, "ctrl+o")
    wait_for(window("fuji-portal"))
    keyboard(tmp, "esc")
    wait_for(window("firefox"))
    run("systemctl --user is-active xdg-desktop-portal-fuji; systemctl --user is-system-running")
    print("Verified Hyprland, wallpaper, shell, audio, Settings, Firefox and Fuji file chooser.")
