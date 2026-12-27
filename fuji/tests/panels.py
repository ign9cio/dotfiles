"""Exercise the shared window lifecycle on a private session bus."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import xml.etree.ElementTree as ET

from gi.repository import Gio


def windows():
    reply = bus.call_sync("local.fuji.Panels", "/local/fuji/Panels/window",
                          "org.freedesktop.DBus.Introspectable", "Introspect",
                          None, None, 0, 3000, None)
    return {node.get("name") for node in ET.fromstring(reply.unpack()[0]).findall("node")}


def wait_for(count):
    deadline = time.monotonic() + 4
    while time.monotonic() < deadline:
        ids = windows()
        if len(ids) == count:
            return ids
        time.sleep(.02)
    raise AssertionError(f"Expected {count} registered windows, got {ids}")


def run(*args):
    subprocess.run([build / "fuji", *args], check=True, timeout=5)


build = Path(sys.argv[1])
bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)
with tempfile.TemporaryDirectory() as root:
    (Path(root) / "fuji").symlink_to(Path.cwd())
    env = dict(os.environ, XDG_CONFIG_HOME=root, XDG_DATA_HOME=root, XDG_STATE_HOME=root + "/state",
               XDG_CACHE_HOME=root + "/cache", G_DEBUG="fatal-criticals",
               GTK_USE_PORTAL="0", GSETTINGS_BACKEND="memory")
    env.pop("GDK_DEBUG", None)
    subprocess.run([build / "fuji", "init"], env=env, check=True)
    service = subprocess.Popen([build / "panels"], env=env)
    try:
        subprocess.run(["gdbus", "wait", "--session", "--timeout", "5", "local.fuji.Panels"], check=True)
        settings = wait_for(1)
        run("monitor")
        resident = wait_for(2)
        assert settings < resident
        run("monitor")
        for args in [("calendar",), ("media",), ("session", "menu")]:
            for _ in range(2):
                run(*args)
                assert resident < wait_for(3)
                run(*args)
                assert resident == wait_for(2)
        for page in ["overview", "audio", "network", "bluetooth", "power", "shell", "appearance", "shortcuts"]:
            run("settings", page)
            assert windows() == resident
    finally:
        service.terminate()
        service.wait(timeout=5)
