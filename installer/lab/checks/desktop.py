"""Check a graphical login and the installed Fuji session."""
import base64
import re
from lib.graphics import keyboard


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
                "systemctl --user is-active fuji-session.target fuji-bar; "
                "sudo -n cat /dev/vcs1 | tr -s ' ' | tail -c 450; fi; "
                "exit 1; fi; sleep 0.25; done")
        except (RuntimeError, TimeoutError) as error:
            raise TimeoutError(f"Guest did not satisfy: {condition}") from error

    def window(name):
        return f"""hyprctl -j activewindow | jq -e '.class == "{name}"'"""

    if not re.fullmatch(rb"[0-9a-f]{40}", password):
        raise ValueError("Expected a lab-generated hex password")
    wait_for("test \"$(cat /sys/class/tty/tty0/active)\" = tty1 && "
             "sudo -n env LC_ALL=C grep -aq '< *lab *>.*password' /dev/vcs1")
    if b"Fuji" not in run("sudo -n cat /dev/vcs1"):
        keyboard(tmp, "up")
        for _ in range(5):
            keyboard(tmp, "right")
            if b"Fuji" in run("sudo -n cat /dev/vcs1"):
                break
        wait_for("sudo -n grep -aq Fuji /dev/vcs1")
        keyboard(tmp, "down")
    keyboard(tmp, "down", *password.decode("ascii"), "ret")
    wait_for("systemctl --user is-active --quiet fuji-session.target && "
             "systemctl --user is-active --quiet fuji-bar.service")
    guest.send(b"export $(systemctl --user show-environment | grep -E '^(WAYLAND_DISPLAY|HYPRLAND_INSTANCE_SIGNATURE)=')")
    guest.expect(guest.prompt)
    wait_for("hyprctl hyprpaper listactive | grep -q /fuji/resources/wallpapers/sumi-fuji.jpg")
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
    run("systemctl --user is-active xdg-desktop-portal-fuji; systemctl --user is-system-running || "
        "{ systemctl --user --failed --no-pager; journalctl --user -b -p err --no-pager -n 8; exit 1; }")
    run("systemctl --user is-active fuji-session.target; "
        "shopt -s nullglob; before=(~/screenshots/*.png); ~/.local/bin/fuji screenshot full; "
        "after=(~/screenshots/*.png); test ${#after[@]} -eq $((${#before[@]} + 1)); "
        "test -s \"${after[-1]}\"; systemctl --user is-enabled docker-notify; "
        "systemctl --user is-active docker-notify")
    keyboard(tmp, "ctrl+shift+q")
    keyboard(tmp, "meta_l+shift+e")
    wait_for("! systemctl --user is-active --quiet fuji-session.target fuji-bar.service && "
             "! systemctl --user show-environment | grep -q '^FUJI_SESSION='")
    print("Verified Fuji login, wallpaper, shell, audio, Settings, Firefox, chooser, screenshot and logout.")
