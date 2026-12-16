"""Run with `make check-portal` in a graphical session, on a private bus."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from gi.repository import Gio, GLib


DEST = "org.freedesktop.impl.portal.desktop.fuji"
PATH = "/org/freedesktop/portal/desktop"
IMPL = "org.freedesktop.impl.portal."
APPEARANCE = "org.freedesktop.appearance"


def call(bus, interface, method, params=None, path=PATH):
    return bus.call_sync(DEST, path, IMPL + interface, method, params, None, 0, 3000, None).unpack()


class Portal(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)
        reply = cls.bus.call_sync("org.freedesktop.DBus", "/org/freedesktop/DBus",
                                  "org.freedesktop.DBus", "RequestName",
                                  GLib.Variant("(su)", ("org.freedesktop.portal.Desktop", 4)),
                                  None, 0, 3000, None)
        if reply.unpack() != (1,):
            raise RuntimeError("Run on an isolated session bus")
        cache = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cache.cleanup)
        cls.theme = Path(cache.name) / "fuji/active.theme"
        cls.theme.parent.mkdir()
        cls.publish("ff0000")
        (cls.theme.parent / "portal").symlink_to(Path.cwd() / "portal")
        (cls.theme.parent / "assets").symlink_to(Path.cwd() / "assets")
        env = dict(os.environ, XDG_CACHE_HOME=cache.name, XDG_CONFIG_HOME=cache.name, XDG_DATA_HOME=cache.name, XDG_STATE_HOME=cache.name,
                   GTK_USE_PORTAL="0", GSETTINGS_BACKEND="memory", G_DEBUG="fatal-criticals")
        proc = subprocess.Popen([sys.argv[1]], env=env)
        cls.addClassCleanup(proc.wait)
        cls.addClassCleanup(proc.terminate)
        loop = GLib.MainLoop()
        watch = Gio.bus_watch_name_on_connection(cls.bus, DEST, 0, lambda *_: loop.quit(), None)
        cls.run_loop(loop)
        Gio.bus_unwatch_name(watch)

    @classmethod
    def publish(cls, rgb):
        new = cls.theme.with_suffix(".tmp")
        new.write_text(f"test solid {rgb} 101010 191919 494646 c09a9c plain 187 Test\n")
        new.replace(cls.theme)

    @staticmethod
    def run_loop(loop):
        def timeout():
            loop.quit()
            return True

        timer = GLib.timeout_add_seconds(4, timeout)
        loop.run()
        GLib.source_remove(timer)

    def test_accent(self):
        params = GLib.Variant("(ss)", (APPEARANCE, "accent-color"))
        self.assertEqual(call(self.bus, "Settings", "Read", params), ((1., 0., 0.),))
        loop = GLib.MainLoop()
        changes = []

        def changed(bus, sender, path, interface, signal, values):
            changes.append(values.unpack())
            loop.quit()

        sub = self.bus.signal_subscribe(DEST, IMPL + "Settings", "SettingChanged", PATH, None, 0, changed)
        self.publish("00ff00")
        self.run_loop(loop)
        self.bus.signal_unsubscribe(sub)
        self.assertEqual(changes, [(APPEARANCE, "accent-color", (0., 1., 0.))])
        self.assertEqual(call(self.bus, "Settings", "ReadAll", GLib.Variant("(as)", (["other.*"],))), ({},))

    def test_concurrent_requests_close_independently(self):
        loop = GLib.MainLoop()
        replies = {}

        def done(bus, result, handle):
            replies[handle] = bus.call_finish(result).unpack()
            if len(replies) == 2:
                loop.quit()

        for path in ["/first", "/second"]:
            self.bus.call(DEST, PATH, IMPL + "Account", "GetUserInformation",
                          GLib.Variant("(ossa{sv})", (path, "example", "", {})),
                          None, 0, 3000, None, done, path)
        # Round trip on the same connection so both dialogs have exported their handles.
        call(self.bus, "Settings", "Read", GLib.Variant("(ss)", (APPEARANCE, "color-scheme")))
        for path in ["/second", "/first"]:
            call(self.bus, "Request", "Close", path=path)
        self.run_loop(loop)
        self.assertEqual(replies, {"/first": (1, {}), "/second": (1, {})})

    def test_unattended_install_is_denied(self):
        params = GLib.Variant("(sa{sv})", ("example", {}))
        self.assertNotEqual(call(self.bus, "DynamicLauncher", "RequestInstallToken", params), (0,))
        other = Gio.DBusConnection.new_for_address_sync(os.environ["DBUS_SESSION_BUS_ADDRESS"],
            Gio.DBusConnectionFlags.AUTHENTICATION_CLIENT | Gio.DBusConnectionFlags.MESSAGE_BUS_CONNECTION,
            None, None)
        with self.assertRaisesRegex(GLib.Error, "AccessDenied"):
            call(other, "DynamicLauncher", "RequestInstallToken", params)
        other.close_sync(None)


if __name__ == "__main__":
    unittest.main(argv=sys.argv[:1])
