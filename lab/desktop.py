"""Optional graphical smoke test for a clean Arch overlay. No guest SSH."""
import base64
from contextlib import contextmanager
import json
import re
import socket
import time

GRAPHICS = ["-display", "egl-headless", "-device", "virtio-vga-gl"]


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
    wait_for("hyprctl hyprpaper listactive | grep -q /fuji/themes/wallpapers/sumi-fuji.jpg")
    # Both audio servers are socket-activated; connect a real client before
    # checking the services, particularly on a VM with no sound card.
    wait_for("pactl info && wpctl status && systemctl --user is-active wireplumber")
    if desktop_image:
        capture(guest, desktop_image)
    run("export PATH=$HOME/.local/bin:$PATH; test -z \"$(hyprctl configerrors)\"; fuji session restart fuji-bar; "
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
