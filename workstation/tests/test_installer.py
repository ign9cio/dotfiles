import hashlib
import json
import os
from pathlib import Path
import pty
import re
import select
import shlex
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
INSTALL = ROOT / "install"
HOST = "dev.example.ts.net"
TARGET = "http://127.0.0.1:49374"
REVISION = "4bd729ea9fc7521f0d3c10725bb12efc67f3334f"

MOCK = r'''
import json
import os
from pathlib import Path
import sys

name = Path(sys.argv[0]).name
args = sys.argv[1:]
logged_args = args
if name == "opencode" and args[:3] == ["service", "set", "password"]:
    logged_args = ["service", "set", "password", "<redacted>"]
with open(os.environ["MOCK_LOG"], "a") as log:
    log.write(json.dumps([name, *logged_args]) + "\n")
if name == "sudo":
    target = Path(sys.argv[0]).parent / args[0]
    if not target.is_file():
        sys.exit("Refusing to execute an unmocked privileged command: " + args[0])
    os.execv(str(target), args)
elif name == "pacman" and args[:2] == ["-Q", "--"]:
    installed = json.loads(os.environ.get("MOCK_INSTALLED_PACKAGES", "[]"))
    sys.exit(0 if args[2] in installed else 1)
elif name == "opencode":
    if args == ["--version"]:
        print("opencode v2.2.7")
    elif args[:2] == ["service", "get"]:
        settings = json.loads(os.environ.get("MOCK_OPENCODE_SETTINGS", "{}"))
        password_file = Path(os.environ["MOCK_PASSWORD_FILE"])
        if args[2] == "password":
            print(password_file.read_text() if password_file.exists() else settings.get("password", "generated-test-server-password"))
        else:
            print(settings.get(args[2], "false" if args[2] in ("remote", "disabled") else ""))
    elif args[:3] == ["service", "set", "password"]:
        # Deliberately echo the test secret: the installer must suppress both streams.
        print(args[3])
        print(args[3], file=sys.stderr)
        if os.environ.get("MOCK_PASSWORD_SET_FAIL") == "1":
            sys.exit(1)
        password_file = Path(os.environ["MOCK_PASSWORD_FILE"])
        password_file.write_text(args[3])
        password_file.chmod(0o600)
    elif args[:2] not in (["service", "stop"], ["service", "set"]):
        sys.exit("Unexpected OpenCode command: " + repr(args))
elif name == "tailscale":
    if args == ["status", "--json"]:
        state_file = Path(os.environ["MOCK_TAILSCALE_STATE_FILE"])
        print(state_file.read_text() if state_file.exists() else os.environ["MOCK_TAILSCALE_STATE"])
        sys.exit(int(os.environ.get("MOCK_TAILSCALE_STATUS_CODE", "0")))
    elif args == ["up"]:
        if os.environ.get("MOCK_TAILSCALE_UP_FAIL") == "1":
            sys.exit(1)
        Path(os.environ["MOCK_TAILSCALE_STATE_FILE"]).write_text(os.environ["MOCK_TAILSCALE_POST_UP_STATE"])
    elif args == ["serve", "status", "--json"]:
        print(os.environ["MOCK_SERVE_CONFIG"])
    elif args != ["serve", "--bg", "--https=443", "http://127.0.0.1:49374"]:
        sys.exit("Unexpected Tailscale command: " + repr(args))
elif name == "curl":
    if "--config" in args:
        credentials = json.loads(sys.stdin.read().partition("=")[2].strip())
        password_file = Path(os.environ["MOCK_PASSWORD_FILE"])
        settings = json.loads(os.environ.get("MOCK_OPENCODE_SETTINGS", "{}"))
        expected = password_file.read_text() if password_file.exists() else settings.get("password", "generated-test-server-password")
        code = "200" if credentials == "opencode:" + expected else "401"
        print(os.environ.get("MOCK_AUTH_HTTP_CODE", code), end="")
    else:
        print(os.environ.get("MOCK_HTTP_CODE", "401"), end="")
'''


GTK_PROBE = r'''
#include <gtk/gtk.h>
#include <math.h>

static int errors;

static void parsing_error(GtkCssProvider *provider, GtkCssSection *section, GError *error, void *data) {
    g_printerr("%s\n", error->message);
    errors++;
}

static void check(GtkWidget *widget, GtkStateFlags state, const char *foreground, const char *background) {
    GtkStyleContext *context = gtk_widget_get_style_context(widget);
    GdkRGBA fg, bg, expected_fg, expected_bg;
#if GTK_MAJOR_VERSION == 3
    gtk_style_context_get_color(context, state, &fg);
    gtk_style_context_get_background_color(context, state, &bg);
#else
    gtk_style_context_save(context);
    gtk_style_context_set_state(context, state);
    gtk_style_context_get_color(context, &fg);
    GtkSnapshot *snapshot = gtk_snapshot_new();
    gtk_snapshot_render_background(snapshot, context, 0, 0, 40, 40);
    GskRenderNode *node = gtk_snapshot_free_to_node(snapshot);
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 40, 40);
    cairo_t *cr = cairo_create(surface);
    if (node) { gsk_render_node_draw(node, cr); gsk_render_node_unref(node); }
    cairo_destroy(cr);
    cairo_surface_flush(surface);
    guint32 pixel = ((guint32 *)cairo_image_surface_get_data(surface))[20 * 40 + 20];
    bg.red = ((pixel >> 16) & 255) / 255.0;
    bg.green = ((pixel >> 8) & 255) / 255.0;
    bg.blue = (pixel & 255) / 255.0;
    bg.alpha = (pixel >> 24) / 255.0;
    cairo_surface_destroy(surface);
    gtk_style_context_restore(context);
#endif
    g_assert_true(gdk_rgba_parse(&expected_fg, foreground));
    g_assert_true(gdk_rgba_parse(&expected_bg, background));
    g_assert_cmpfloat_with_epsilon(fg.red, expected_fg.red, 0.001);
    g_assert_cmpfloat_with_epsilon(fg.green, expected_fg.green, 0.001);
    g_assert_cmpfloat_with_epsilon(fg.blue, expected_fg.blue, 0.001);
    g_assert_cmpfloat_with_epsilon(fg.alpha, expected_fg.alpha, 0.001);
    g_assert_cmpfloat_with_epsilon(bg.red, expected_bg.red, 0.001);
    g_assert_cmpfloat_with_epsilon(bg.green, expected_bg.green, 0.001);
    g_assert_cmpfloat_with_epsilon(bg.blue, expected_bg.blue, 0.001);
    g_assert_cmpfloat_with_epsilon(bg.alpha, expected_bg.alpha, 0.001);
}

int main(int argc, char **argv) {
#if GTK_MAJOR_VERSION == 3
    if (!gtk_init_check(&argc, &argv)) return 77;
#else
    if (!gtk_init_check()) return 77;
#endif
    g_object_set(gtk_settings_get_default(), "gtk-enable-animations", FALSE, NULL);
    GtkCssProvider *provider = gtk_css_provider_new();
    g_signal_connect(provider, "parsing-error", G_CALLBACK(parsing_error), NULL);
#if GTK_MAJOR_VERSION == 3
    gtk_css_provider_load_from_path(provider, argv[1], NULL);
#else
    gtk_css_provider_load_from_path(provider, argv[1]);
#endif
    g_assert_cmpint(errors, ==, 0);
#if GTK_MAJOR_VERSION == 3
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
#else
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),
        GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
    GtkWidget *window = gtk_window_new();
#endif
    check(window, 0, "#f0f0f0", "#0f0f0f");
    GtkWidget *button = gtk_button_new_with_label("Cancel");
    check(button, 0, "#f0f0f0", "#262626");
    check(button, GTK_STATE_FLAG_PRELIGHT, "#f0f0f0", "#393939");
    check(button, GTK_STATE_FLAG_CHECKED, "#f0f0f0", "#393939");
    check(button, GTK_STATE_FLAG_ACTIVE, "#f0f0f0", "#4c4c4c");
    check(button, GTK_STATE_FLAG_INSENSITIVE, "#767676", "#191919");
    GtkStyleContext *context = gtk_widget_get_style_context(button);
    gtk_style_context_add_class(context, "suggested-action");
    check(button, 0, "#f0f0f0", "#262626");
    check(button, GTK_STATE_FLAG_PRELIGHT, "#f0f0f0", "#393939");
    check(button, GTK_STATE_FLAG_INSENSITIVE, "#767676", "#191919");
    gtk_style_context_remove_class(context, "suggested-action");
    gtk_style_context_add_class(context, "destructive-action");
    check(button, 0, "#ac8a8c", "#262626");
    GtkWidget *tree = gtk_tree_view_new(), *row = gtk_list_box_row_new();
    GtkStateFlags states[] = {GTK_STATE_FLAG_SELECTED,
        GTK_STATE_FLAG_SELECTED | GTK_STATE_FLAG_FOCUSED,
        GTK_STATE_FLAG_SELECTED | GTK_STATE_FLAG_BACKDROP,
        GTK_STATE_FLAG_SELECTED | GTK_STATE_FLAG_PRELIGHT};
    for (unsigned i = 0; i < G_N_ELEMENTS(states); i++) {
        check(tree, states[i], "#f0f0f0", "#262626");
        check(row, states[i], "#f0f0f0", "#262626");
    }
    GtkWidget *toggle = gtk_switch_new();
    check(toggle, GTK_STATE_FLAG_CHECKED, "#8f8aac", "#393939");
    GtkWidget *entry = gtk_entry_new();
    check(entry, 0, "#f0f0f0", "#0f0f0f");
    check(entry, GTK_STATE_FLAG_INSENSITIVE, "#767676", "#0f0f0f");
    g_print("PASS: GTK %d widget colors, selections, and disabled controls\n", GTK_MAJOR_VERSION);
    return 0;
}
'''


class InstallerTests(unittest.TestCase):
    def setUp(self):
        base = "/tmp/opencode" if Path("/tmp/opencode").is_dir() else None
        self.temp = tempfile.TemporaryDirectory(dir=base)
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)
        self.home = self.directory / "different user's home"
        self.home.mkdir()
        self.config = self.home / ".config"
        self.data = self.home / ".local/share"
        self.cache = self.data / "dotfiles/mountain" / REVISION
        self.bin = self.directory / "bin"
        self.bin.mkdir()
        self.log = self.directory / "commands.jsonl"
        mock = self.bin / "mock.py"
        mock.write_text(f"#!{sys.executable}\n" + MOCK)
        mock.chmod(0o755)
        for command in ("sudo", "pacman", "make", "gtk-update-icon-cache", "npm", "opencode", "tailscale",
                        "tailscaled", "systemctl", "loginctl", "curl", "chsh", "usermod"):
            (self.bin / command).symlink_to(mock)
        self.env = {
            **os.environ,
            "HOME": str(self.home),
            "XDG_CONFIG_HOME": str(self.home / ".config"),
            "XDG_DATA_HOME": str(self.home / ".local/share"),
            "XDG_CACHE_HOME": str(self.home / ".cache"),
            "PATH": f"{self.bin}:{os.environ['PATH']}",
            "USER": "not-the-real-user",
            "SUDO_USER": "also-not-the-real-user",
            "MOCK_LOG": str(self.log),
            "MOCK_PASSWORD_FILE": str(self.directory / "server-password"),
            "MOCK_TAILSCALE_STATE": json.dumps({"BackendState": "Running", "Self": {"DNSName": HOST + "."}}),
            "MOCK_TAILSCALE_STATE_FILE": str(self.directory / "tailscale-state.json"),
            "MOCK_TAILSCALE_POST_UP_STATE": json.dumps({"BackendState": "Running", "Self": {"DNSName": HOST + "."}}),
            "MOCK_SERVE_CONFIG": "{}",
        }
        # Never pass a real developer credential to mocked commands or test logs.
        self.env.pop("OPENCODE_PASSWORD", None)

    def commands(self):
        return [json.loads(line) for line in self.log.read_text().splitlines()] if self.log.exists() else []

    def run_installer(self, *args):
        return subprocess.run(
            ["bash", str(INSTALL / "install"), *args], cwd=self.directory,
            env=self.env, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=20,
        )

    def run_bash(self, code, stdin=subprocess.DEVNULL, *, dry_run=False):
        prelude = '''set -euo pipefail
DRY_RUN=$3
INSTALL_DIR=$1
DOTFILES_REPO=$2
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}"
source "$INSTALL_DIR/lib/common.sh"
source "$INSTALL_DIR/core/install.sh"
source "$INSTALL_DIR/desktop/install.sh"
'''
        return subprocess.run(
            ["bash", "-c", prelude + code, "test", str(INSTALL), str(ROOT), str(dry_run).lower()],
            cwd=self.directory, env=self.env, stdin=stdin, capture_output=True, text=True, timeout=20,
        )

    def assert_success(self, result):
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def cached_ports(self):
        for name in ("gtk/gtk-3.0/gtk.gresource", "icons/index.theme", "REVISION"):
            path = self.cache / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("cached test asset")

    def test_no_arguments_is_full_help_and_has_no_side_effects(self):
        result = self.run_installer()
        self.assert_success(result)
        self.assertEqual(result.stdout, self.run_installer("--help").stdout)
        for option in ("--core", "--desktop", "--service all", "--activate", "--dry-run"):
            self.assertIn(option, result.stdout)
        self.assertEqual(list(self.home.iterdir()), [])
        self.assertEqual(self.commands(), [])

    def test_invalid_options_fail_before_any_actions(self):
        for args in (("--unknown",), ("--service",), ("--service", "../core"),
                     ("--activate",), ("--core", "--activate"), ("--dry-run",)):
            with self.subTest(args=args):
                self.assertNotEqual(self.run_installer(*args).returncode, 0)
        self.assertEqual(list(self.home.iterdir()), [])
        self.assertEqual(self.commands(), [])

    def test_core_dry_run_has_no_desktop_or_service_work(self):
        result = self.run_installer("--core", "--dry-run")
        self.assert_success(result)
        self.assertIn("neovim", result.stdout)
        self.assertIn("@opencode/cli@2.2.7", result.stdout)
        self.assertIn("Linking bundled OpenCode skills.", result.stdout)
        self.assertIn(str(ROOT / "config/opencode/skills"), result.stdout)
        self.assertIn(".config/opencode/skills", result.stdout)
        for unwanted in ("hyprland", "waybar", "opencode-desktop", "wl-clipboard", "docker", "systemctl"):
            self.assertNotIn(unwanted, result.stdout)
        # The core skill's name includes tailscale; installing its Markdown is
        # not the same as preparing or activating the optional network service.
        self.assertNotIn("tailscale curl jq", result.stdout)
        self.assertNotIn("tailscale serve", result.stdout)
        self.assertNotIn("git config --global", result.stdout)
        self.assertNotIn("pacman -R ", result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_core_setup_and_manifests_live_in_core_directory(self):
        for name in ("install.sh", "packages_pacman.txt", "packages_yay.txt", "packages_npm.txt"):
            with self.subTest(name=name):
                self.assertTrue((INSTALL / "core" / name).is_file())
        for name in ("core.sh", "packages_pacman.txt", "packages_yay.txt",
                     "packages_npm.txt", "unnecessary_packages.txt"):
            with self.subTest(old_name=name):
                self.assertFalse((INSTALL / name).exists())

    def test_core_links_preview_skill_without_changing_private_opencode_settings(self):
        config = self.home / ".config/opencode"
        config.mkdir(parents=True)
        settings = {
            "opencode.json": '{"model":"keep-this-model"}',
            "service.json": '{"password":"fake-test-password"}',
        }
        for filename, content in settings.items():
            (config / filename).write_text(content)
        (config / "cli.json").write_text('{"theme":"old-unmanaged-theme"}')
        auth = self.home / ".local/share/opencode/auth.json"
        auth.parent.mkdir(parents=True)
        auth.write_text('{"provider":"fake-test-credential"}')
        code = '''
source "$INSTALL_DIR/core/install.sh"
install_pacman_manifest() { :; }
install_aur_manifest() { :; }
install_npm_manifest() { :; }
prepare_core
'''
        self.assert_success(self.run_bash(code))
        self.assert_success(self.run_bash(code))
        self.assertTrue((config / "skills").is_symlink())
        self.assertEqual((config / "skills").resolve(), ROOT / "config/opencode/skills")
        skill = config / "skills/tailscale-preview"
        source = ROOT / "config/opencode/skills/tailscale-preview"
        self.assertEqual(skill.resolve(), source)
        self.assertTrue((skill / "SKILL.md").is_file())
        self.assertTrue((skill / "references/ssr.md").is_file())
        for filename, content in settings.items():
            self.assertEqual((config / filename).read_text(), content)
        self.assertEqual((config / "cli.json").resolve(), ROOT / "config/opencode/cli.json")
        self.assertEqual(auth.read_text(), '{"provider":"fake-test-credential"}')
        self.assertEqual(list(config.glob("skills.bak.*")), [])
        self.assertFalse(any(command[0] in ("opencode", "tailscale", "systemctl", "loginctl")
                             for command in self.commands()))

    def test_desktop_is_independent_and_not_activated_by_default(self):
        result = self.run_installer("--desktop", "--dry-run")
        self.assert_success(result)
        self.assertIn("hyprland", result.stdout)
        self.assertIn("firefox", result.stdout)
        self.assertIn("pacman -R --noconfirm -- network-manager-applet nm-connection-editor pavucontrol", result.stdout)
        self.assertNotIn("brave", result.stdout)
        self.assertNotIn("firefox", (INSTALL / "desktop/unnecessary_packages.txt").read_text().splitlines())
        self.assertRegex(
            (ROOT / "config/hypr/modules/settings.lua").read_text(), r'\bbrowser\s*=\s*"firefox"',
        )
        self.assertIn("firefox-workspace", (ROOT / "config/hypr/modules/window-rules.lua").read_text())
        self.assertNotIn("neovim", result.stdout)
        self.assertNotIn("systemctl", result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_desktop_removes_only_installed_superseded_controls(self):
        self.cached_ports()
        (self.bin / "yay").symlink_to(self.bin / "mock.py")
        self.env["MOCK_INSTALLED_PACKAGES"] = json.dumps(
            ["networkmanager", "wireplumber", "nm-connection-editor", "pavucontrol", "waybar", "slurp"],
        )
        self.assert_success(self.run_installer("--desktop"))
        self.env["MOCK_INSTALLED_PACKAGES"] = "[]"
        self.assert_success(self.run_installer("--desktop"))

        commands = self.commands()
        removal = ["pacman", "-R", "--noconfirm", "--", "nm-connection-editor", "pavucontrol", "waybar", "slurp"]
        self.assertEqual([command for command in commands if command[:2] == ["pacman", "-R"]], [removal])
        packages = next(cmd for cmd in commands if cmd[:2] == ["pacman", "-Syu"] and "hyprland" in cmd)
        self.assertTrue({"networkmanager", "libnm", "libpulse", "upower", "playerctl",
                         "xdg-desktop-portal", "xdg-desktop-portal-gtk", "xdg-desktop-portal-hyprland",
                          "json-glib", "libdbusmenu-gtk3", "wayland-protocols", "wayland", "polkit",
                          "hyprlock", "hypridle", "gtk-layer-shell", "gtk3", "libwireplumber"} <= set(packages))
        build = commands.index(["make", "-s", "-C", str(self.config / "fuji"), "build"])
        self.assertLess(commands.index(packages), build)
        self.assertLess(build, commands.index(removal))
        self.assertEqual((self.home / ".local/bin/fuji").resolve(), ROOT / "config/scripts/fuji")
        for unit in ("fuji-auth", "fuji-clipboard", "fuji-idle", "fuji-bar", "fuji-modes",
                     "fuji-panels", "xdg-desktop-portal-fuji"):
            self.assertEqual((self.config / f"systemd/user/{unit}.service").resolve(),
                             ROOT / f"config/systemd/user/{unit}.service")

    def test_retire_only_managed_desktop_links_including_dangling_units(self):
        units = self.config / "systemd/user"
        wants = units / "graphical-session.target.wants"
        wants.mkdir(parents=True)
        (units / "waybar.service").symlink_to(ROOT / "config/systemd/user/waybar.service")
        (wants / "waybar.service").symlink_to("../waybar.service")
        (self.config / "rofi").symlink_to(ROOT / "config/rofi")
        (self.config / "waybar").symlink_to(self.home / "personal-bar")
        (self.config / "dunst").mkdir()
        self.assert_success(self.run_bash("retire_desktop_links\nretire_desktop_links\n"))
        for old in (units / "waybar.service", wants / "waybar.service", self.config / "rofi"):
            self.assertFalse(old.is_symlink())
        self.assertTrue((self.config / "waybar").is_symlink())
        self.assertTrue((self.config / "dunst").is_dir())

    def test_hyprland_close_keybind_is_graceful(self):
        keybinds = (ROOT / "config/hypr/modules/keybinds.lua").read_text()
        close = keybinds.split('hl.bind(mainMod .. " + Q",', 1)[1].split("end)", 1)[0]
        self.assertIn("local.fuji.Panels cancel", close)
        self.assertIn("hl.dsp.window.close()", close)
        self.assertNotIn("hl.dsp.window.kill()", close)

    def test_core_symlinks_static_configs_without_touching_opencode_private_data(self):
        directory = self.config / "opencode"
        directory.mkdir(parents=True)
        server = directory / "opencode.json"
        server.write_text('{"providers": {"private": {}}}')
        auth = directory / "auth.json"
        auth.write_text("keep local data")
        (directory / "cli.json").write_text('{"theme": {"name": "old"}}')
        self.assert_success(self.run_bash("link_core_configs\nlink_core_configs\n"))
        self.assertFalse(directory.is_symlink())
        self.assertEqual((directory / "cli.json").resolve(), ROOT / "config/opencode/cli.json")
        self.assertEqual(
            (directory / "themes/mountain.json").resolve(), ROOT / "config/opencode/themes/mountain.json",
        )
        self.assertEqual(server.read_text(), '{"providers": {"private": {}}}')
        self.assertEqual(auth.read_text(), "keep local data")
        for name in ("glow.yml", "mountain.json"):
            self.assertEqual((self.config / "glow" / name).resolve(), ROOT / "config/glow" / name)
        self.assertEqual(list(self.home.rglob("*.bak.*")), [])

    def test_desktop_symlinks_configs_and_firefox_files_without_merging(self):
        self.cached_ports()
        qt = self.config / "qtengine"
        qt.mkdir(parents=True)
        legacy_menu = self.config / "menu"
        legacy_menu.symlink_to(ROOT / "config/menu")
        (qt / "config.json").write_text('{"local": "replaced by managed configuration"}')
        (qt / "generated-data").write_text("keep")
        profiles = (
            self.config / "mozilla/firefox/example.default",
            self.home / ".mozilla/firefox/legacy.default",
        )
        for profile in profiles:
            (profile / "chrome").mkdir(parents=True)
            (profile / "prefs.js").write_text("browser-owned preferences")
            (profile / "extensions.json").write_text("browser-owned extension state")
            (profile / "user.js").write_text("old managed preferences")
            (profile / "chrome/userChrome.css").write_text("old managed stylesheet")
        legacy_content = profiles[0] / "chrome/mountain-content.css"
        legacy_content.symlink_to(ROOT / "config/firefox/mountain-content.css")
        unmanaged_content = profiles[1] / "chrome/mountain-content.css"
        unmanaged_content.write_text("keep unrelated local stylesheet")
        self.assert_success(self.run_bash('''
curl() { printf 'Unexpected download\\n' >&2; return 1; }
link_desktop_configs
retire_desktop_links
link_desktop_configs
retire_desktop_links
'''))
        self.assertEqual((self.config / "fuji").resolve(), ROOT / "config/fuji")
        self.assertEqual((self.config / "xdg-desktop-portal/hyprland-portals.conf").resolve(),
                         ROOT / "config/fuji/hyprland-portals.conf")
        for link in ("xdg-desktop-portal/portals/fuji.portal",
                     "dbus-1/services/org.freedesktop.impl.portal.desktop.fuji.service"):
            self.assertEqual((self.home / ".local/share" / link).resolve(), ROOT / "config/fuji" / Path(link).name)
        wallpaper = (self.config / "hypr/hyprpaper.conf").read_text()
        startup_print = re.search(r"^\s*path = (.+)$", wallpaper, re.M).group(1)
        self.assertTrue((self.home / startup_print.removeprefix("~/")).is_file())
        art = self.config / "fuji"
        for asset in ("Makefile", "fuji.c", "lib/ui.c", "lib/base.css", "lib/theme.c", "lib/catalog.c",
                      "panels/region.c", "clipboard/clipboard.c", "services/auth.c", "hyprlock.conf", "hypridle.conf",
                      "bar/mountain.css", "styles/fuji/mountain-symbolic.svg",
                      "services/launcher.c", "services/launcher.css", "notifications/notifications.c",
                      "notifications/notifications.css", "notifications/notifications.xml",
                      "panels/settings/settings.c", "panels/settings/settings.h", "lib/preferences.c", "lib/preferences.h",
                      "panels/controls.css", "panels/control.c", "lib/events.c", "panels/settings/audio.c",
                      "panels/settings/network.c", "panels/settings/bluetooth.c", "panels/settings/power.c",
                      "services/battery.c", "panels/media.c", "panels/calendar.c", "panels/session.c",
                      "bar/bar.c", "bar/bar.css", "bar/bar-workspaces.c", "bar/bar-status.c", "bar/bar-tray.c",
                      "services/osd.c", "panels/monitor.c", "panels/monitor.css", "panels/panels.c"):
            self.assertTrue((art / asset).is_file(), asset)
        self.assertEqual((self.data / "dbus-1/services/local.fuji.Panels.service").resolve(),
                         art.resolve() / "panels/local.fuji.Panels.service")
        for theme in (art / "themes").read_text().splitlines():
            key = theme.split()[0]
            wallpaper = art / "views" / f"{key}.jpg"
            self.assertTrue(wallpaper.is_file(), wallpaper)
        self.assertEqual((self.data / "fonts/FujiStatus.ttf").resolve(), art.resolve() / "styles/fonts/FujiStatus.ttf")
        for helper in ("scripts/fuji", "scripts/level", "scripts/screenshot"):
            self.assertTrue(os.access(self.config / helper, os.X_OK), helper)
        for version in ("3.0", "4.0"):
            for name in ("gtk.css", "settings.ini"):
                self.assertEqual(
                    (self.config / f"gtk-{version}" / name).resolve(), ROOT / f"config/gtk-{version}" / name,
                )
            self.assertEqual(
                (self.config / f"gtk-{version}/mountain-widgets.css").resolve(),
                ROOT / "config/gtk/mountain-widgets.css",
            )
        self.assertEqual((qt / "config.json").resolve(), ROOT / "config/qtengine/config.json")
        self.assertEqual((qt / "generated-data").read_text(), "keep")
        self.assertFalse(legacy_menu.exists())
        self.assertFalse(legacy_menu.is_symlink())
        for profile in profiles:
            self.assertEqual((profile / "user.js").resolve(), ROOT / "config/firefox/user.js")
            for name in ("userChrome.css", "userContent.css", "mountain-chrome.css"):
                self.assertEqual((profile / "chrome" / name).resolve(), ROOT / "config/firefox" / name)
            self.assertEqual((profile / "prefs.js").read_text(), "browser-owned preferences")
            self.assertEqual((profile / "extensions.json").read_text(), "browser-owned extension state")
        self.assertFalse(legacy_content.is_symlink())
        self.assertEqual(unmanaged_content.read_text(), "keep unrelated local stylesheet")
        self.assertEqual((self.data / "themes/Mountain").resolve(), self.cache / "gtk")
        self.assertEqual((self.data / "icons/Mountain").resolve(), self.cache / "icons")
        self.assertEqual(list(self.home.rglob("*.bak.*")), [])

    def test_gtk_versions_share_widget_rules_and_readable_selection_colors(self):
        for version in ("3.0", "4.0"):
            css = (ROOT / f"config/gtk-{version}/gtk.css").read_text()
            colors = dict(re.findall(r"@define-color\s+(\w+)\s+(#[0-9a-f]{6});", css))
            self.assertEqual(colors["accent_color"], "#8f8aac")
            for name in ("accent_bg_color", "theme_selected_bg_color", "theme_unfocused_selected_bg_color"):
                self.assertEqual(colors[name], "#262626")
            for name in ("accent_fg_color", "theme_selected_fg_color", "theme_unfocused_selected_fg_color"):
                self.assertEqual(colors[name], "#f0f0f0")
            self.assertIn('@import "mountain-widgets.css";', css)
            if version == "4.0":
                self.assertIn("--accent-bg-color: #262626;", css)
                self.assertIn("--accent-fg-color: #f0f0f0;", css)
        widgets = (ROOT / "config/gtk/mountain-widgets.css").read_text()
        widgets = re.sub(r"/\*.*?\*/", "", widgets, flags=re.S)
        for selector in (".view:selected", "row:selected", "selection", "menuitem:hover",
                         "modelbutton:hover"):
            with self.subTest(selector=selector):
                rule = next(body for selectors, body in re.findall(r"([^{}]+)\{([^{}]+)\}", widgets)
                            if selector in [item.strip() for item in selectors.split(",")])
                self.assertIn("background-color: @theme_selected_bg_color;", rule)
                self.assertIn("color: @theme_selected_fg_color;", rule)
        colored_fills = {
            selector.strip()
            for selectors, rule in re.findall(r"([^{}]+)\{([^{}]+)\}", widgets)
            if "background-color: @accent_color;" in rule
            for selector in selectors.split(",")
        }
        self.assertEqual(colored_fills, {
            "switch:checked slider", "progressbar progress", "scale highlight",
            "scale slider:active", "scrollbar slider:active",
        })
        thunar = (ROOT / "config/gtk-3.0/thunar.css").read_text()
        for selectors, rule in re.findall(r"([^{}]+)\{([^{}]+)\}", thunar):
            if ":selected" in selectors.replace(":not(:selected)", ""):
                self.assertIn("@theme_selected_bg_color", rule)
                self.assertIn("@theme_selected_fg_color", rule)

    def test_gtk_control_icons_follow_icon_theme_defaults(self):
        widgets = (ROOT / "config/gtk/mountain-widgets.css").read_text()
        widgets = re.sub(r"/\*.*?\*/", "", widgets, flags=re.S)
        self.assertNotIn("-gtk-icon-style:", widgets)
        for version in ("3.0", "4.0"):
            settings = (ROOT / f"config/gtk-{version}/settings.ini").read_text()
            self.assertIn("gtk-icon-theme-name=Mountain", settings)

    def test_gtk_widget_colors_render_with_native_toolkits(self):
        compiler, pkg_config = shutil.which("cc"), shutil.which("pkg-config")
        if not compiler or not pkg_config:
            self.skipTest("GTK development tools are not installed")
        source = self.directory / "gtk-colors.c"
        source.write_text(GTK_PROBE)
        tested = []
        for version, package in (("3.0", "gtk+-3.0"), ("4.0", "gtk4")):
            if subprocess.run([pkg_config, "--exists", package]).returncode:
                continue
            with self.subTest(version=version):
                config = self.config / f"gtk-{version}"
                config.mkdir(parents=True)
                (config / "gtk.css").symlink_to(ROOT / f"config/gtk-{version}/gtk.css")
                (config / "mountain-widgets.css").symlink_to(ROOT / "config/gtk/mountain-widgets.css")
                if version == "3.0":
                    (config / "thunar.css").symlink_to(ROOT / "config/gtk-3.0/thunar.css")
                flags = shlex.split(subprocess.check_output(
                    [pkg_config, "--cflags", "--libs", package], text=True,
                ))
                executable = self.directory / f"gtk-{version}-colors"
                self.assert_success(subprocess.run(
                    [compiler, "-Wno-deprecated-declarations", str(source), "-o", str(executable), *flags],
                    capture_output=True, text=True, timeout=30,
                ))
                result = subprocess.run(
                    [str(executable), str(config / "gtk.css")],
                    env={**self.env, "GTK_THEME": "Adwaita:dark"}, cwd=self.directory,
                    capture_output=True, text=True, timeout=20,
                )
                if result.returncode == 77:
                    continue
                self.assert_success(result)
                tested.append(version)
        if not tested:
            self.skipTest("No GTK development libraries or graphical display available")

    def test_firefox_selection_colors_cover_modern_and_legacy_chrome_widgets(self):
        chrome = (ROOT / "config/firefox/mountain-chrome.css").read_text()
        content = (ROOT / "config/firefox/userContent.css").read_text()
        for stylesheet in (chrome, content):
            self.assertIn("--color-accent-primary-selected: #8f8aac !important;", stylesheet)
            self.assertIn("--text-color-accent-primary-selected: #0f0f0f !important;", stylesheet)
            self.assertIn("--button-text-color-primary: #0f0f0f !important;", stylesheet)
            self.assertIn("accent-color: #8f8aac !important;", stylesheet)
        for property_name in (
            "--urlbarView-highlight-background",
            "--urlbarview-background-color-selected",
        ):
            self.assertIn(f"{property_name}: #8f8aac !important;", chrome)
        for property_name in ("--urlbarView-highlight-color", "--urlbarview-text-color-selected"):
            self.assertIn(f"{property_name}: #0f0f0f !important;", chrome)
        for selector in (
            ".urlbarView-row[selected]",
            "richlistbox > richlistitem[selected]",
            "treechildren::-moz-tree-row(selected)",
            'menuitem[_moz-menuactive="true"]',
        ):
            self.assertIn(selector, chrome)

    def test_firefox_content_colors_only_apply_to_explicit_internal_pages(self):
        css = (ROOT / "config/firefox/userContent.css").read_text()
        self.assertNotRegex(css, r"(?m)^\s*@import\b")
        css = re.sub(r"/\*.*?\*/", "", css, flags=re.S)
        allowed = {
            "about:newtab", "about:home", "about:preferences",
            "about:addons", "about:downloads", "about:logins", "about:config",
            "about:profiles", "about:processes", "about:performance",
        }
        seen = set()
        cursor = 0
        while css[cursor:].strip():
            document = re.match(r"\s*@-moz-document\s+([^{}]+)\{", css[cursor:])
            self.assertIsNotNone(document, "Content styles must be scoped with @-moz-document")
            urls = set(re.findall(r'url(?:-prefix)?\("([^"]+)"\)', document[1]))
            self.assertTrue(urls)
            self.assertTrue(urls <= allowed, urls - allowed)
            self.assertNotIn("regexp", document[1])
            self.assertNotIn("domain(", document[1])
            seen.update(urls)
            cursor += document.end()
            depth = 1
            while depth and cursor < len(css):
                depth += (css[cursor] == "{") - (css[cursor] == "}")
                cursor += 1
            self.assertEqual(depth, 0, "Unbalanced internal-page stylesheet")
        self.assertEqual(seen, allowed)

    def test_dry_run_does_not_write_download_or_activate(self):
        self.assert_success(self.run_bash(
            "link_core_configs\nlink_desktop_configs\nactivate_desktop\n", dry_run=True,
        ))
        self.assertEqual(list(self.home.iterdir()), [])
        self.assertEqual(self.commands(), [])

    def test_desktop_leaves_excluded_apps_untouched(self):
        self.cached_ports()
        names = (
            "menu/local",
            "Code - OSS/User/settings.json", "Code/User/settings.json", "VSCodium/User/settings.json",
            "zed/settings.json", "cava/config", "fuzzel/fuzzel.ini",
            "BetterDiscord/themes/custom.theme.css", "Vencord/settings/settings.json",
            "Equicord/settings/settings.json", "vesktop/themes/custom.theme.css",
            "equibop/themes/custom.theme.css", "legcord/themes/custom.theme.css",
            "spicetify/config-xpui.ini", "spicetify/Themes/custom/color.ini",
        )
        for name in names:
            path = self.config / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("leave this alone")
        snapshots = {}
        for name in {Path(name).parts[0] for name in names}:
            directory = self.config / name
            snapshots[directory] = {
                path.relative_to(directory): path.read_bytes()
                for path in directory.rglob("*") if path.is_file()
            }
        self.assert_success(self.run_bash("link_desktop_configs\n"))
        for directory, expected in snapshots.items():
            actual = {
                path.relative_to(directory): path.read_bytes()
                for path in directory.rglob("*") if path.is_file()
            }
            self.assertEqual(actual, expected, directory)
            self.assertFalse(any(path.is_symlink() for path in directory.rglob("*")))

    def test_ports_download_extract_only_selected_assets_and_reuse_cache(self):
        source = self.directory / f"Mountain-{REVISION}"
        for name in ("gtk/gtk-3.0/gtk.gresource", "icons/index.theme", "other/not-installed"):
            path = source / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("test asset")
        archive = self.directory / "upstream.tar.gz"
        with tarfile.open(archive, "w:gz") as tar:
            tar.add(source, arcname=source.name)
        self.env["TEST_ARCHIVE"] = str(archive)
        self.assert_success(self.run_bash('''
curl() {
    while (( $# )); do
        if [[ "$1" == --output ]]; then
            cp -- "$TEST_ARCHIVE" "$2"
            return
        fi
        shift
    done
    return 1
}
install_mountain_ports
curl() { printf 'Cache was not reused\\n' >&2; return 1; }
install_mountain_ports
'''))
        self.assertTrue((self.cache / "gtk/gtk-3.0/gtk.gresource").is_file())
        self.assertTrue((self.cache / "icons/index.theme").is_file())
        self.assertIn(["gtk-update-icon-cache", "--quiet", "--index-only", str(self.cache / "icons")], self.commands())
        self.assertTrue((self.cache / "LICENSE").is_file())
        self.assertTrue((self.cache / "REVISION").is_file())
        self.assertFalse((self.cache / "other").exists())

    def test_failed_download_does_not_mark_ports_installed(self):
        result = self.run_bash("curl() { return 1; }\ninstall_mountain_ports\n")
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse((self.cache / "REVISION").exists())
        self.assertFalse((self.data / "themes/Mountain").exists())

    def test_activation_calls_native_desktop_commands_without_config_edits(self):
        log = self.directory / "commands"
        self.env["TEST_LOG"] = str(log)
        self.assert_success(self.run_bash('''
gsettings() { printf 'gsettings %s\\n' "$*" >> "$TEST_LOG"; }
sudo() { printf 'sudo %s\\n' "$*" >> "$TEST_LOG"; }
systemctl() { printf 'systemctl %s\\n' "$*" >> "$TEST_LOG"; }
activate_desktop
'''))
        commands = log.read_text().splitlines()
        for key, value in (("gtk-theme", "Mountain"), ("icon-theme", "Mountain"), ("color-scheme", "prefer-dark")):
            self.assertIn(f"gsettings set org.gnome.desktop.interface {key} {value}", commands)
        self.assertFalse(self.config.exists())

    def test_profiles_have_no_python_runtime_dependency(self):
        for profile in ("core", "desktop"):
            packages = (INSTALL / profile / "packages_pacman.txt").read_text().splitlines()
            self.assertNotIn("python", packages)
            self.assertNotIn("mountain.py", (INSTALL / profile / "install.sh").read_text())

    def test_neovim_sign_column_matches_editor_background_after_theme_reload(self):
        nvim = shutil.which("nvim")
        if nvim is None:
            self.skipTest("Neovim is not installed")
        plugin = self.directory / "mountain"
        colors = plugin / "vim/colors"
        colors.mkdir(parents=True)
        (colors / "mountain.vim").write_text('''
highlight clear
let g:colors_name = "mountain"
highlight Normal guifg=#f0f0f0 guibg=#0f0f0f
highlight SignColumn guifg=#4c4c4c guibg=#191919
highlight link CursorLineSign SignColumn
''')
        script = self.directory / "gutter-test.lua"
        script.write_text(f'''
vim.opt.rtp:prepend({json.dumps(str(ROOT / "config/nvim"))})
local theme = dofile({json.dumps(str(ROOT / "config/nvim/lua/plugins/theme.lua"))})
theme.init({{ dir = {json.dumps(str(plugin))} }})
local diagnostics = vim.deepcopy(vim.diagnostic.config())
theme.config()
for _ = 1, 2 do
    local background = vim.api.nvim_get_hl(0, {{ name = "Normal", link = false }}).bg
    for _, group in ipairs({{ "SignColumn", "CursorLineSign" }}) do
        local highlight = vim.api.nvim_get_hl(0, {{ name = group, link = false }})
        assert(highlight.bg == background, group .. " background does not match Normal")
        assert(highlight.fg == 0x4c4c4c, group .. " foreground changed")
    end
    assert(vim.deep_equal(diagnostics, vim.diagnostic.config()), "Diagnostic options changed")
    vim.cmd("colorscheme mountain")
end
vim.cmd("qa!")
''')
        result = subprocess.run(
            [nvim, "--headless", "-u", "NONE", "-i", "NONE", "-n", "-l", str(script)],
            cwd=self.directory, env=self.env, stdin=subprocess.DEVNULL,
            capture_output=True, text=True, timeout=20,
        )
        self.assert_success(result)

    def test_neovim_diagnostics_render_nerd_font_signs(self):
        nvim = shutil.which("nvim")
        if nvim is None:
            self.skipTest("Neovim is not installed")
        script = self.directory / "diagnostic-icons-test.lua"
        script.write_text(f'''
vim.diagnostic.config({{ underline = false, virtual_text = false }})
local before = vim.deepcopy(vim.diagnostic.config())
dofile({json.dumps(str(ROOT / "config/nvim/lua/set.lua"))})
local icons = {{ '󰅚', '󰀪', '󰋽', '󰌶' }}
local after = vim.deepcopy(vim.diagnostic.config())
for severity, icon in ipairs(icons) do
    assert(after.signs.text[severity] == icon, "Wrong configured icon for severity " .. severity)
end
before.signs = nil
after.signs = nil
assert(vim.deep_equal(before, after), "Unrelated diagnostic options changed")
local buffer = vim.api.nvim_get_current_buf()
vim.api.nvim_buf_set_lines(buffer, 0, -1, false, {{ "error", "warning", "info", "hint" }})
local namespace = vim.api.nvim_create_namespace("nerd-font-signs-test")
local diagnostics = {{}}
for severity = 1, 4 do
    diagnostics[#diagnostics + 1] = {{
        lnum = severity - 1, col = 0, message = "test diagnostic", severity = severity,
    }}
end
vim.diagnostic.set(namespace, buffer, diagnostics)
local signs = vim.api.nvim_buf_get_extmarks(buffer, -1, 0, -1, {{ details = true, type = "sign" }})
assert(#signs == 4, "Expected one diagnostic sign for each severity")
for _, sign in ipairs(signs) do
    local text = sign[4].sign_text:gsub("%s", "")
    assert(text == icons[sign[2] + 1], "Rendered diagnostic sign is not the Nerd Font icon")
end
vim.cmd("qa!")
''')
        result = subprocess.run(
            [nvim, "--headless", "-u", "NONE", "-i", "NONE", "-n", "-l", str(script)],
            cwd=self.directory, env=self.env, stdin=subprocess.DEVNULL,
            capture_output=True, text=True, timeout=20,
        )
        self.assert_success(result)

    def test_zellij_theme_matches_fuji_and_lualine_surfaces_and_accent(self):
        theme = (ROOT / "config/zellij/themes/mountain.kdl").read_text()
        components = {
            name: dict(re.findall(r'(\w+)\s+"(#[0-9a-f]{6})"', body))
            for name, body in re.findall(r'(\w+)\s*\{([^{}]*)\}', theme)
        }
        palette = dict(re.findall(
            r'@define-color\s+(\w+)\s+(#[0-9a-f]{6});',
            (ROOT / "config/fuji/styles/themes/mountain.css").read_text(),
        ))
        lualine = dict(re.findall(
            r'(\w+)\s*=\s*"(#[0-9a-f]{6})"',
            (ROOT / "config/nvim/lua/mountain_palette.lua").read_text(),
        ))
        for name in ("text_unselected", "ribbon_unselected"):
            with self.subTest(component=name):
                self.assertEqual(components[name]["background"], palette["surface"])
                self.assertEqual(components[name]["background"], lualine["surface"])
        for name, attribute in (
            ("ribbon_selected", "background"),
            ("text_unselected", "emphasis_2"),
            ("frame_selected", "base"),
        ):
            with self.subTest(component=name, attribute=attribute):
                self.assertEqual(components[name][attribute], palette["blue"])
                self.assertEqual(components[name][attribute], lualine["blue"])
        self.assertEqual(components["ribbon_selected"]["base"], lualine["bg"])
        self.assertEqual(components["ribbon_hover"]["background"], lualine["overlay"])
        self.assertEqual(components["exit_code_success"]["base"], lualine["green"])
        self.assertEqual(components["exit_code_error"]["base"], lualine["red"])

    def test_zellij_statusbar_uses_bundled_plugin_and_lualine_session_badge(self):
        config = (ROOT / "config/zellij/config.kdl").read_text()
        self.assertIn('default_layout "mountain"', config)
        self.assertIn('zjstatus location="file:~/.config/zellij/plugins/zjstatus.wasm"', config)
        self.assertIn(
            'format_left "#[fg=$fg,bg=$overlay,bold] {session} #[fg=$overlay,bg=$surface]{mode}{tabs}"',
            config,
        )
        self.assertIn('format_right ""', config)
        self.assertNotIn("command_", config)
        self.assertIn('format_space "#[bg=$surface]"', config)
        self.assertEqual(config.count("{session}"), 1)
        self.assertRegex(
            (ROOT / "config/zellij/layouts/mountain.kdl").read_text(),
            r"\n    tab\n",
        )
        palette = dict(re.findall(
            r'@define-color\s+(\w+)\s+(#[0-9a-f]{6});',
            (ROOT / "config/fuji/styles/themes/mountain.css").read_text(),
        ))
        for name in ("surface", "overlay", "blue"):
            self.assertIn(f'color_{name} "{palette[name]}"', config)
        self.assertIn(f'color_fg "{palette["text"]}"', config)
        for name in ("mountain.kdl", "mountain.swap.kdl"):
            with self.subTest(layout=name):
                layout = (ROOT / "config/zellij/layouts" / name).read_text()
                self.assertIn('pane size=1 borderless=true', layout)
                self.assertIn('plugin location="zjstatus"', layout)
                self.assertNotIn("compact-bar", layout)
        plugin = (ROOT / "config/zellij/plugins/zjstatus.wasm").read_bytes()
        self.assertEqual(plugin[:8], b"\x00asm\x01\x00\x00\x00")
        self.assertEqual(
            hashlib.sha256(plugin).hexdigest(),
            "282ceab219e56e1908c9fac33907241fe6c3e1ef7d85faab3e5f438cef87b8fe",
        )
        self.assertIn("MIT License", (ROOT / "config/zellij/plugins/zjstatus.LICENSE").read_text())

    def test_zellij_modes_are_inverted_chevrons_and_active_tab_matches_session_badge(self):
        config = (ROOT / "config/zellij/config.kdl").read_text()
        formats = dict(re.findall(r'^\s+(\w+)\s+"([^"]*)"', config, re.M))
        for mode, accent in {
            "normal": "blue", "locked": "magenta", "resize": "orange",
            "pane": "orange", "tab": "orange", "scroll": "cyan",
            "enter_search": "yellow", "search": "yellow", "rename_tab": "magenta",
            "rename_pane": "magenta", "session": "magenta", "move": "orange",
            "prompt": "orange", "tmux": "orange",
        }.items():
            with self.subTest(mode=mode):
                self.assertTrue(formats[f"mode_{mode}"].startswith(
                    f"#[fg=$surface,bg=${accent}]#[fg=$surface,bg=${accent},bold] ",
                ))
                self.assertTrue(formats[f"mode_{mode}"].endswith(
                    f" #[fg=${accent},bg=$surface]",
                ))
                self.assertEqual(formats[f"mode_{mode}"].count(""), 2)
        badge_style = "#[fg=$fg,bg=$overlay,bold]"
        self.assertIn(badge_style, formats["format_left"])
        self.assertIn(badge_style, formats["tab_active"])
        self.assertNotIn("$blue", formats["tab_active"])

    def test_opencode_theme_has_complete_v2_tokens_and_hue_scales(self):
        theme = json.loads((ROOT / "config/opencode/themes/mountain.json").read_text())
        base = theme["base"]
        self.assertNotIn("defs", theme)
        self.assertNotIn("theme", theme)
        for key in ("text", "background", "border", "scrollbar", "diff", "syntax", "markdown"):
            self.assertIn(key, base)
        for key in ("text", "background"):
            for variant in ("primary", "secondary", "destructive"):
                self.assertIn("base", base[key]["action"][variant])
        self.assertEqual(len(base["syntax"]), 9)
        self.assertEqual(len(base["markdown"]), 14)
        hues = theme["dark"]["hue"]
        for name in ("gray", "red", "orange", "yellow", "green", "cyan", "blue", "purple"):
            self.assertEqual(set(hues[name]), {str(step) for step in range(100, 1000, 100)})
        for name in ("accent", "interactive", "neutral"):
            self.assertIn(hues[name].removeprefix("$hue."), hues)
        self.assertEqual(base["background"]["base"], "#0f0f0f")
        self.assertEqual(base["text"]["base"], "#f0f0f0")

    def test_all_services_are_deduplicated_and_do_not_select_profiles(self):
        result = self.run_installer("--service", "all", "--service=docker", "--service", "all", "--dry-run")
        self.assert_success(result)
        self.assertEqual(result.stdout.count("docker docker-compose lazydocker"), 1)
        self.assertNotIn("@opencode/cli", result.stdout)
        self.assertIn("openssh", result.stdout)
        self.assertIn("tailscale curl jq", result.stdout)
        self.assertNotIn("npm install", result.stdout)
        for unwanted in ("neovim", "hyprland", "waybar", "pnpm", "tree-sitter-cli", "usermod"):
            self.assertNotIn(unwanted, result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_combined_dry_run_has_one_upgrade_and_explicit_activation(self):
        result = self.run_installer("--core", "--desktop", "--service", "all", "--activate", "--dry-run")
        self.assert_success(result)
        self.assertEqual(result.stdout.count("pacman -Syu"), 1)
        self.assertEqual(result.stdout.count("@opencode/cli@2.2.7"), 1)
        self.assertIn("systemctl --user enable --now ssh-agent.service", result.stdout)
        self.assertIn("systemctl --user enable fuji-bar.service", result.stdout)
        self.assertNotIn("systemctl --user enable waybar.service", result.stdout)
        self.assertNotIn("gamepad", result.stdout)
        self.assertNotIn("enable --now ssh-add", result.stdout)
        self.assertIn("tailscale serve --bg --https=443", result.stdout)
        self.assertNotIn("tailscale funnel", result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    @unittest.skipIf(os.geteuid() == 0, "Real preparation correctly rejects root")
    def test_preparation_links_only_selected_units_and_never_activates(self):
        self.env["OPENCODE_PASSWORD"] = "SECRET_MARKER-password"
        result = self.run_installer("--service", "all")
        self.assert_success(result)
        self.assertNotIn("SECRET_MARKER", result.stdout + result.stderr)
        units = self.home / ".config/systemd/user"
        self.assertTrue((units / "ssh-agent.service").is_symlink())
        self.assertTrue((units / "opencode.service").is_symlink())
        self.assertFalse((units / "fuji-bar.service").exists())
        environment = self.home / ".config/dotfiles/opencode.env"
        self.assertEqual(stat.S_IMODE(environment.stat().st_mode), 0o600)
        self.assertIn(str(self.bin), environment.read_text())
        self.assertNotIn("SECRET_MARKER", environment.read_text())
        self.assertFalse(Path(self.env["MOCK_PASSWORD_FILE"]).exists())
        self.assertFalse(any(command[0] == "npm" for command in self.commands()))
        self.assertFalse(any(command[0] in ("systemctl", "loginctl", "tailscale") for command in self.commands()))

    def test_opencode_service_requires_core_cli_before_preparing_dependencies(self):
        result = self.run_bash('''
source "$INSTALL_DIR/services/opencode-tailscale.sh"
command() {
    if [[ "$*" == "-v opencode" ]]; then
        return 1
    fi
    builtin command "$@"
}
opencode_tailscale_prepare
''')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("OpenCode is part of --core", result.stderr)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_opencode_service_dry_run_allows_core_cli_to_be_installed_later(self):
        result = self.run_bash('''
source "$INSTALL_DIR/services/opencode-tailscale.sh"
DRY_RUN=true
command() {
    if [[ "$*" == "-v opencode" ]]; then
        return 1
    fi
    builtin command "$@"
}
opencode_tailscale_prepare
''')
        self.assert_success(result)
        self.assertNotIn("npm install", result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_tailscale_preparation_uses_arch_package_without_starting_or_signing_in(self):
        result = self.run_bash('source "$INSTALL_DIR/services/opencode-tailscale.sh"\nopencode_tailscale_prepare\n')
        self.assert_success(result)
        self.assertIn(["pacman", "-Syu", "--needed", "--noconfirm", "tailscale", "curl", "jq"], self.commands())
        self.assertFalse(any(command[0] in ("curl", "systemctl", "tailscale") for command in self.commands()))

    def test_tailscale_preparation_checks_daemon_was_installed(self):
        result = self.run_bash('''
source "$INSTALL_DIR/services/opencode-tailscale.sh"
command() {
    if [[ "$*" == "-v tailscaled" ]]; then
        return 1
    fi
    builtin command "$@"
}
opencode_tailscale_prepare
''')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Required command not found: tailscaled", result.stderr)
        self.assertFalse((self.home / ".config/systemd/user/opencode.service").exists())

    def test_conflicting_file_is_replaced_without_backups_and_reruns_are_noops(self):
        source = self.directory / "source"
        source.write_text("managed settings")
        dest = self.home / ".config/example"
        dest.parent.mkdir(parents=True)
        dest.write_text("old settings")
        self.env.update(TEST_SRC=str(source), TEST_DEST=str(dest))
        code = 'create_symlink "$TEST_SRC" "$TEST_DEST"\n'
        self.assert_success(self.run_bash(code))
        self.assert_success(self.run_bash(code))
        self.assertEqual(dest.resolve(), source)
        self.assertTrue(dest.is_symlink())
        self.assertEqual(dest.read_text(), "managed settings")
        self.assertEqual(list(dest.parent.glob("example.bak.*")), [])

    def test_conflicting_symlink_is_replaced_without_changing_its_old_target(self):
        source = self.directory / "source"
        source.write_text("managed settings")
        original = self.directory / "original"
        original.write_text("leave this alone")
        dest = self.home / "example"
        dest.symlink_to(original)
        self.env.update(TEST_SRC=str(source), TEST_DEST=str(dest))
        self.assert_success(self.run_bash('create_symlink "$TEST_SRC" "$TEST_DEST"\n'))
        self.assertEqual(dest.resolve(), source)
        self.assertEqual(original.read_text(), "leave this alone")
        self.assertEqual(list(dest.parent.glob("example.bak.*")), [])

    def test_conflicting_directory_is_replaced_without_backups(self):
        source = self.directory / "source"
        source.mkdir()
        (source / "managed.txt").write_text("managed settings")
        dest = self.home / "example"
        dest.mkdir()
        (dest / "old.txt").write_text("old settings")
        outside = self.directory / "outside"
        outside.mkdir()
        (outside / "keep.txt").write_text("keep this")
        (dest / "external-link").symlink_to(outside)
        self.env.update(TEST_SRC=str(source), TEST_DEST=str(dest))
        self.assert_success(self.run_bash('create_symlink "$TEST_SRC" "$TEST_DEST"\n'))
        self.assertTrue(dest.is_symlink())
        self.assertEqual(dest.resolve(), source)
        self.assertEqual((dest / "managed.txt").read_text(), "managed settings")
        self.assertFalse((dest / "old.txt").exists())
        self.assertEqual((outside / "keep.txt").read_text(), "keep this")
        self.assertEqual(list(dest.parent.glob("example.bak.*")), [])

    def test_directory_replacement_dry_run_preserves_existing_contents(self):
        source = self.directory / "source"
        source.mkdir()
        dest = self.home / "example"
        dest.mkdir()
        (dest / "keep.txt").write_text("keep this")
        self.env.update(TEST_SRC=str(source), TEST_DEST=str(dest))
        result = self.run_bash('create_symlink "$TEST_SRC" "$TEST_DEST"\n', dry_run=True)
        self.assert_success(result)
        self.assertIn("rm -rf", result.stdout)
        self.assertFalse(dest.is_symlink())
        self.assertEqual((dest / "keep.txt").read_text(), "keep this")
        self.assertEqual(list(dest.parent.glob("example.bak.*")), [])

    def test_manifest_reader_ignores_comments_blank_lines_and_whitespace(self):
        manifest = self.directory / "packages.txt"
        manifest.write_text("# comment\n\n  git  # inline comment\n jq\t\nlast-package")
        self.env["TEST_MANIFEST"] = str(manifest)
        result = self.run_bash('read_packages "$TEST_MANIFEST"\nprintf "%s\\n" "${PACKAGES[@]}"\n')
        self.assert_success(result)
        self.assertEqual(result.stdout.splitlines(), ["git", "jq", "last-package"])

    def test_unmanaged_environment_is_preserved(self):
        file = self.home / ".config/dotfiles/opencode.env"
        file.parent.mkdir(parents=True)
        file.write_text("keep this local file")
        result = self.run_bash('source "$INSTALL_DIR/services/opencode-tailscale.sh"\nopencode_write_environment\n')
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(file.read_text(), "keep this local file")

    def test_environment_file_symlink_is_not_followed(self):
        original = self.directory / "original.env"
        original.write_text("# Managed by dotfiles: OpenCode service PATH\nkeep this")
        file = self.home / ".config/dotfiles/opencode.env"
        file.parent.mkdir(parents=True)
        file.symlink_to(original)
        result = self.run_bash('source "$INSTALL_DIR/services/opencode-tailscale.sh"\nopencode_write_environment\n')
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(original.read_text(), "# Managed by dotfiles: OpenCode service PATH\nkeep this")

    def test_docker_privileges_use_actual_account_not_environment_username(self):
        result = self.run_bash('''
source "$INSTALL_DIR/services/docker.sh"
id() {
    case "$1" in
        -un) printf 'actual-account\\n' ;;
        -nG) printf 'users\\n' ;;
    esac
}
docker_activate
''')
        self.assert_success(result)
        self.assertIn(["sudo", "usermod", "-aG", "docker", "actual-account"], self.commands())
        self.assertNotIn("not-the-real-user", result.stdout)

    def check_serve_config(self, config):
        self.env["MOCK_SERVE_CONFIG"] = json.dumps(config)
        return self.run_bash(f'''
source "$INSTALL_DIR/services/opencode-tailscale.sh"
opencode_check_serve_config {shlex.quote(HOST)} "$MOCK_SERVE_CONFIG"
''')

    @staticmethod
    def own_proxy():
        return {"TCP": {"443": {"HTTPS": True}}, "Web": {
            HOST + ":443": {"Handlers": {"/": {"Proxy": TARGET}}}},
            "AllowFunnel": {HOST + ":443": False}}

    def test_serve_accepts_empty_or_matching_private_config_and_other_ports(self):
        other = {"TCP": {"8443": {"HTTPS": True}}, "Web": {
            HOST + ":8443": {"Handlers": {"/": {"Proxy": "http://127.0.0.1:8000"}}}}}
        own_with_other = self.own_proxy()
        own_with_other["TCP"].update(other["TCP"])
        own_with_other["Web"].update(other["Web"])
        for config in ({}, None, self.own_proxy(), other, own_with_other):
            with self.subTest(config=config):
                self.assert_success(self.check_serve_config(config))

    def test_serve_rejects_funnel_foreground_tcp_and_other_handlers(self):
        public = self.own_proxy()
        public["AllowFunnel"][HOST + ":443"] = True
        different = self.own_proxy()
        different["Web"][HOST + ":443"]["Handlers"]["/"]["Proxy"] = "http://127.0.0.1:8000"
        additional = self.own_proxy()
        additional["Web"][HOST + ":443"]["Handlers"]["/other"] = {"Text": "hello"}
        foreground = {"Foreground": {"session": self.own_proxy()}}
        tcp = {"TCP": {"443": {"TCPForward": "127.0.0.1:8000"}}}
        for config in (public, different, additional, foreground, tcp):
            with self.subTest(config=config):
                self.assertNotEqual(self.check_serve_config(config).returncode, 0)
        self.assertEqual(self.commands(), [])

    def activate_opencode(self, stdin=subprocess.DEVNULL):
        return self.run_bash('source "$INSTALL_DIR/services/opencode-tailscale.sh"\nopencode_tailscale_activate\n', stdin=stdin)

    def activate_opencode_interactively(self):
        self.env.setdefault("OPENCODE_PASSWORD", "test-server-password")
        master, slave = pty.openpty()
        try:
            return self.activate_opencode(stdin=slave)
        finally:
            os.close(slave)
            os.close(master)

    def test_password_is_set_verified_and_not_logged_even_with_tracing(self):
        password = 'SECRET_MARKER correct horse \\ battery "staple"'
        self.env["OPENCODE_PASSWORD"] = password
        result = self.run_bash('source "$INSTALL_DIR/services/opencode-tailscale.sh"\nset -x\nopencode_tailscale_activate\n')
        self.assert_success(result)
        self.assertNotIn("SECRET_MARKER", result.stdout + result.stderr)
        self.assertEqual(Path(self.env["MOCK_PASSWORD_FILE"]).read_text(), password)
        commands = self.commands()
        self.assertIn(["opencode", "service", "set", "password", "<redacted>"], commands)
        authenticated = next(i for i, command in enumerate(commands) if command[0] == "curl" and "--config" in command)
        proxy = commands.index(["tailscale", "serve", "--bg", "--https=443", TARGET])
        self.assertLess(authenticated, proxy)
        self.assertFalse(any("SECRET_MARKER" in argument for command in commands for argument in command))

    def test_invalid_password_is_rejected_before_stopping_server(self):
        for password in ("", "short!!", "long-enough-password\nnewline", "long-enough-password\rcarriage"):
            with self.subTest(password=password):
                self.env["OPENCODE_PASSWORD"] = password
                result = self.activate_opencode()
                self.assertNotEqual(result.returncode, 0)
        self.assertNotIn(["opencode", "service", "stop"], self.commands())
        self.assertFalse(Path(self.env["MOCK_PASSWORD_FILE"]).exists())

    def test_eight_character_password_is_accepted(self):
        self.env["OPENCODE_PASSWORD"] = "abc123!?"
        self.assert_success(self.activate_opencode())
        self.assertEqual(Path(self.env["MOCK_PASSWORD_FILE"]).read_text(), "abc123!?")

    def test_password_set_failure_is_redacted_and_does_not_publish(self):
        self.env.update(OPENCODE_PASSWORD="SECRET_MARKER-password", MOCK_PASSWORD_SET_FAIL="1")
        result = self.activate_opencode()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Failed to set", result.stderr)
        self.assertNotIn("SECRET_MARKER", result.stdout + result.stderr)
        self.assertNotIn(["tailscale", "serve", "--bg", "--https=443", TARGET], self.commands())

    def test_rejected_configured_password_is_not_published(self):
        self.env.update(OPENCODE_PASSWORD="SECRET_MARKER-password", MOCK_AUTH_HTTP_CODE="401")
        result = self.activate_opencode()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("password was rejected", result.stderr)
        self.assertNotIn("SECRET_MARKER", result.stdout + result.stderr)
        self.assertNotIn(["tailscale", "serve", "--bg", "--https=443", TARGET], self.commands())

    def test_same_password_is_not_reset(self):
        self.env["OPENCODE_PASSWORD"] = "generated-test-server-password"
        result = self.activate_opencode()
        self.assert_success(result)
        self.assertIn("password is unchanged", result.stdout)
        self.assertNotIn(["opencode", "service", "set", "password", "<redacted>"], self.commands())

    def test_noninteractive_setup_without_password_preserves_existing_password(self):
        self.assert_success(self.activate_opencode())
        self.assertNotIn(["opencode", "service", "get", "password"], self.commands())
        self.assertNotIn(["opencode", "service", "set", "password", "<redacted>"], self.commands())

    def test_password_dry_run_never_reads_or_sets_secret(self):
        self.env["OPENCODE_PASSWORD"] = "SECRET_MARKER-password"
        result = self.run_installer("--service", "opencode-tailscale", "--activate", "--dry-run")
        self.assert_success(result)
        self.assertNotIn("SECRET_MARKER", result.stdout + result.stderr)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def prompt_password(self, responses):
        master, slave = pty.openpty()
        code = '''set -euo pipefail
INSTALL_DIR=$1
source "$INSTALL_DIR/lib/common.sh"
source "$INSTALL_DIR/services/opencode-tailscale.sh"
password=$(opencode_read_password)
[[ "$password" == "${EXPECTED_PASSWORD:-}" ]]
'''
        process = subprocess.Popen(
            ["bash", "-c", code, "test", str(INSTALL)], cwd=self.directory, env=self.env,
            stdin=slave, stdout=slave, stderr=slave,
        )
        os.close(slave)
        output = b""
        try:
            for prompt, response in zip((b"Enter keeps existing): ", b"Confirm OpenCode password: "), responses):
                while prompt not in output:
                    readable, _, _ = select.select([master], [], [], 5)
                    self.assertTrue(readable, "Password prompt timed out")
                    chunk = os.read(master, 4096)
                    self.assertTrue(chunk, "Password prompt closed unexpectedly")
                    output += chunk
                os.write(master, response.encode() + b"\n")
            process.wait(timeout=5)
            while select.select([master], [], [], 0)[0]:
                try:
                    chunk = os.read(master, 4096)
                except OSError:
                    break
                if not chunk:
                    break
                output += chunk
            return process.returncode, output.decode()
        finally:
            if process.poll() is None:
                process.kill()
                process.wait(timeout=5)
            os.close(master)

    def test_terminal_password_prompt_is_hidden_and_confirmed(self):
        password = "SECRET_MARKER-strong-password"
        self.env["EXPECTED_PASSWORD"] = password
        code, output = self.prompt_password([password, password])
        self.assertEqual(code, 0, output)
        self.assertNotIn("SECRET_MARKER", output)

    def test_terminal_password_mismatch_is_rejected(self):
        code, output = self.prompt_password(["SECRET_MARKER-strong-password", "different-password"])
        self.assertNotEqual(code, 0)
        self.assertIn("Passwords do not match", output)
        self.assertNotIn("SECRET_MARKER", output)

    def test_terminal_enter_keeps_existing_password(self):
        code, output = self.prompt_password([""])
        self.assertEqual(code, 0, output)
        self.assertNotIn("Confirm OpenCode password", output)

    def test_opencode_activation_requires_login_before_stopping_server(self):
        self.env["MOCK_TAILSCALE_STATE"] = '{"BackendState":"NeedsLogin"}'
        self.env["MOCK_TAILSCALE_STATUS_CODE"] = "1"
        result = self.activate_opencode()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("sudo tailscale up", result.stderr)
        self.assertNotIn(["tailscale", "up"], self.commands())
        self.assertNotIn(["opencode", "service", "stop"], self.commands())

    def test_interactive_tailscale_login_completes_before_stopping_opencode(self):
        self.env["MOCK_TAILSCALE_STATE"] = '{"BackendState":"NeedsLogin"}'
        self.env["MOCK_TAILSCALE_STATUS_CODE"] = "1"
        self.assert_success(self.activate_opencode_interactively())
        commands = self.commands()
        daemon = commands.index(["systemctl", "enable", "--now", "tailscaled.service"])
        login = commands.index(["tailscale", "up"])
        stop = commands.index(["opencode", "service", "stop"])
        statuses = [i for i, command in enumerate(commands) if command == ["tailscale", "status", "--json"]]
        self.assertLess(daemon, statuses[0])
        self.assertLess(statuses[0], login)
        self.assertLess(login, statuses[1])
        self.assertLess(statuses[1], stop)

    def test_interactive_tailscale_reconnection_uses_up_without_reset_flags(self):
        self.env["MOCK_TAILSCALE_STATE"] = '{"BackendState":"Stopped"}'
        self.assert_success(self.activate_opencode_interactively())
        self.assertIn(["tailscale", "up"], self.commands())
        self.assertFalse(any("--reset" in command or "--force-reauth" in command for command in self.commands()))

    def test_tailscale_login_failure_does_not_stop_opencode(self):
        self.env.update(MOCK_TAILSCALE_STATE='{"BackendState":"NeedsLogin"}', MOCK_TAILSCALE_UP_FAIL="1")
        result = self.activate_opencode_interactively()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("sign-in/reconnection failed", result.stderr)
        self.assertNotIn(["opencode", "service", "stop"], self.commands())

    def test_tailscale_requires_running_state_after_login_before_stopping_opencode(self):
        self.env.update(MOCK_TAILSCALE_STATE='{"BackendState":"NeedsLogin"}',
                        MOCK_TAILSCALE_POST_UP_STATE='{"BackendState":"NeedsMachineAuth"}')
        result = self.activate_opencode_interactively()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("pending device approval", result.stderr)
        self.assertNotIn(["opencode", "service", "stop"], self.commands())

    def test_pending_tailscale_device_approval_is_reported_without_reauth(self):
        self.env["MOCK_TAILSCALE_STATE"] = '{"BackendState":"NeedsMachineAuth"}'
        result = self.activate_opencode()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Approve this device", result.stderr)
        self.assertNotIn(["tailscale", "up"], self.commands())
        self.assertNotIn(["opencode", "service", "stop"], self.commands())

    def test_invalid_tailscale_status_does_not_start_login_or_stop_opencode(self):
        self.env.update(MOCK_TAILSCALE_STATE="not valid JSON", MOCK_TAILSCALE_STATUS_CODE="1")
        result = self.activate_opencode_interactively()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Cannot read Tailscale status", result.stderr)
        self.assertNotIn(["tailscale", "up"], self.commands())
        self.assertNotIn(["opencode", "service", "stop"], self.commands())

    def test_opencode_activation_rejects_conflicts_before_stopping_server(self):
        public = self.own_proxy()
        public["AllowFunnel"][HOST + ":443"] = True
        self.env["MOCK_SERVE_CONFIG"] = json.dumps(public)
        self.assertNotEqual(self.activate_opencode().returncode, 0)
        self.assertNotIn(["opencode", "service", "stop"], self.commands())

    def test_opencode_checks_authentication_before_creating_private_proxy(self):
        self.assert_success(self.activate_opencode())
        commands = self.commands()
        enable = commands.index(["systemctl", "--user", "enable", "--now", "opencode.service"])
        curl = next(i for i, command in enumerate(commands) if command[0] == "curl")
        proxy = commands.index(["tailscale", "serve", "--bg", "--https=443", TARGET])
        self.assertLess(enable, curl)
        self.assertLess(curl, proxy)
        self.assertNotIn(["tailscale", "up"], commands)
        self.assertIn(["opencode", "service", "set", "hostname", "127.0.0.1"], commands)
        self.assertFalse(any("funnel" in command or "reset" in command for command in commands))

    def test_unauthenticated_backend_is_not_published(self):
        self.env["MOCK_HTTP_CODE"] = "200"
        self.assertNotEqual(self.activate_opencode().returncode, 0)
        self.assertNotIn(["tailscale", "serve", "--bg", "--https=443", TARGET], self.commands())

    def test_opencode_activation_disables_public_remote_and_restores_shared_service(self):
        self.env["MOCK_OPENCODE_SETTINGS"] = json.dumps({
            "hostname": "0.0.0.0", "port": "4096", "remote": "true", "disabled": "true"})
        self.assert_success(self.activate_opencode())
        for key, value in (("hostname", "127.0.0.1"), ("port", "49374"), ("remote", "false"), ("disabled", "false")):
            self.assertIn(["opencode", "service", "set", key, value], self.commands())

    def test_no_account_specific_paths_or_ssh_key_name_remain(self):
        for path in ("config/systemd/user/ssh-add.service", "config/zsh/modules/package_managers.zsh",
                     "config/btop/btop.conf", "config/hypr/hyprpaper.conf", "install/install"):
            content = (ROOT / path).read_text()
            self.assertNotIn("/home/ign9cio", content)
            self.assertNotIn(".ssh/github", content)
            self.assertNotIn("ig.peralta", content)


if __name__ == "__main__":
    unittest.main()
