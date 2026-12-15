import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
INSTALL = ROOT / "installer"
REVISION = "4bd729ea9fc7521f0d3c10725bb12efc67f3334f"

MOCK = r'''
import json
import os
from pathlib import Path
import sys

name = Path(sys.argv[0]).name
args = sys.argv[1:]
with open(os.environ["MOCK_LOG"], "a") as log:
    log.write(json.dumps([name, *args]) + "\n")
if name == "sudo":
    target = Path(sys.argv[0]).parent / args[0]
    if not target.is_file():
        sys.exit("Refusing to execute an unmocked privileged command: " + args[0])
    os.execv(str(target), args)
elif name == "pacman" and args[:2] == ["-Q", "--"]:
    installed = json.loads(os.environ.get("MOCK_INSTALLED_PACKAGES", "[]"))
    sys.exit(0 if args[2] in installed else 1)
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
        for command in ("sudo", "pacman", "make", "gtk-update-icon-cache", "usermod", "systemctl", "curl", "gsettings"):
            (self.bin / command).symlink_to(mock)
        self.env = {
            **os.environ,
            "HOME": str(self.home),
            "XDG_CONFIG_HOME": str(self.home / ".config"),
            "XDG_DATA_HOME": str(self.home / ".local/share"),
            "XDG_CACHE_HOME": str(self.home / ".cache"),
            "PATH": f"{self.bin}:{os.environ['PATH']}",
            "MOCK_LOG": str(self.log),
        }

    def commands(self):
        return [json.loads(line) for line in self.log.read_text().splitlines()] if self.log.exists() else []

    def run_installer(self, *args, root=ROOT):
        return subprocess.run(
            [root / "install", *args], cwd=self.directory,
            env=self.env, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=20,
        )

    def run_bash(self, code, stdin=subprocess.DEVNULL, *, dry_run=False):
        prelude = '''set -euo pipefail
DRY_RUN=$3
INSTALL_DIR=$1
ROOT=$2
SOURCE=$ROOT
REPO=$(dirname "$ROOT")
DEV=true
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}"
source "$INSTALL_DIR/common.sh"
source "$INSTALL_DIR/desktop.sh"
source "$INSTALL_DIR/migrate.sh"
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

    def test_desktop_is_independent_and_not_activated_by_default(self):
        standalone = self.directory / "core"
        shutil.copytree(ROOT, standalone, symlinks=True)
        self.assertFalse(any(p.is_symlink() for p in standalone.rglob("*")))
        result = self.run_installer("--dry-run", root=standalone)
        self.assert_success(result)
        for required in ("hyprland", "ly", "firefox", "inter-font", "ttf-firacode-nerd",
                         "noto-fonts-cjk", "noto-fonts-emoji", "ttf-liberation", "kitty", "starship", "zsh"):
            self.assertIn(required, result.stdout.split())
        plan = result.stdout.replace(str(self.directory), "")
        for unwanted in ("pacman -R", "workstation", "discord", "opencode", "docker", "neovim", "htop", "npm"):
            self.assertNotIn(unwanted, plan)
        self.assertIn("/usr/share/fuji/shell", result.stdout)
        self.assertIn("/usr/share/fuji/mountain/icons", result.stdout)
        self.assertNotIn("codeload.github.com", result.stdout)
        self.assertIn("fuji-desktop.pkg.tar.zst", result.stdout)
        self.assertNotIn("firefox", (INSTALL / "unnecessary_packages.txt").read_text().splitlines())
        self.assertRegex(
            (ROOT / "config/hypr/modules/settings.lua").read_text(), r'\bbrowser\s*=\s*"firefox"',
        )
        rules = "\n".join(p.read_text() for p in (ROOT / "config/hypr").rglob("*.lua"))
        for personal in ("firefox-workspace", "eDP-1", "HDMI-A-1", "caps:escape", "latam", "opencode", "discord"):
            self.assertNotIn(personal, rules)
        for invalid in ("--headless", "--workstation", "--service", "--desktop"):
            self.assertNotEqual(self.run_installer(invalid, "--dry-run").returncode, 0)
        self.assertNotIn("systemctl", result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_explicit_migration_removes_only_installed_superseded_controls(self):
        self.cached_ports()
        self.env["MOCK_INSTALLED_PACKAGES"] = json.dumps(
            ["networkmanager", "wireplumber", "nm-connection-editor", "pavucontrol", "waybar", "slurp"],
        )
        self.assert_success(self.run_installer("--dev"))
        self.assertFalse(any(command[:2] == ["pacman", "-R"] for command in self.commands()))
        self.assert_success(self.run_installer("--migrate"))
        self.env["MOCK_INSTALLED_PACKAGES"] = "[]"
        self.assert_success(self.run_installer("--migrate"))

        commands = self.commands()
        removal = ["pacman", "-R", "--noconfirm", "--", "nm-connection-editor", "pavucontrol", "waybar", "slurp"]
        self.assertEqual([command for command in commands if command[:2] == ["pacman", "-R"]], [removal])
        packages = next(cmd for cmd in commands if cmd[:2] == ["pacman", "-Syu"] and "hyprland" in cmd)
        self.assertTrue({"networkmanager", "libnm", "libpulse", "upower", "playerctl",
                         "xdg-desktop-portal", "xdg-desktop-portal-gtk", "xdg-desktop-portal-hyprland",
                          "json-glib", "libdbusmenu-gtk3", "wayland", "polkit",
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
        (units / "waybar.service").symlink_to(ROOT.parent / "config/systemd/user/waybar.service")
        (wants / "waybar.service").symlink_to("../waybar.service")
        (self.config / "rofi").symlink_to(ROOT.parent / "config/rofi")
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

    def test_dev_install_reuses_the_checkout_and_preserves_extensions_on_rerun(self):
        self.cached_ports()
        profile = self.config / "mozilla/firefox/example.default"
        profile.mkdir(parents=True)
        (profile / "prefs.js").write_text("private")
        self.assert_success(self.run_installer("--dev"))
        self.assertEqual((self.config / "fuji").resolve(), ROOT / "shell")
        self.assertEqual((self.home / ".zshrc").resolve(), ROOT / "config/zsh/.zshrc")
        self.assertEqual((self.config / "starship.toml").resolve(), ROOT / "config/starship/starship.toml")
        (self.home / ".zshrc").unlink()
        (self.home / ".zshrc").write_text("personal settings")
        (self.config / "starship.toml").unlink()
        (self.config / "starship.toml").symlink_to(self.home / "my-prompt")
        self.assert_success(self.run_installer("--dev"))
        self.assertEqual((self.home / ".zshrc").read_text(), "personal settings")
        self.assertEqual((self.config / "starship.toml").readlink(), self.home / "my-prompt")
        self.assertEqual(list(profile.iterdir()), [profile / "prefs.js"])
        self.assertEqual((profile / "prefs.js").read_text(), "private")
        self.assertFalse((self.config / "fuji-workstation").exists())
        self.assertFalse((self.config / "nvim").exists())
        self.assertFalse((self.config / "systemd/user/docker-notify.service").exists())

    def test_switching_install_mode_retargets_enabled_units_and_only_fuji_defaults(self):
        self.cached_ports()
        self.assert_success(self.run_installer("--dev"))
        units = self.config / "systemd/user"
        enabled = units / "graphical-session.target.wants"
        enabled.mkdir()
        unit = "fuji-bar.service"
        (enabled / unit).symlink_to((units / unit).resolve())
        (enabled / "fuji-idle.service").symlink_to("../fuji-idle.service")
        alternate = self.directory / "new checkout"
        shutil.copytree(ROOT, alternate)
        self.assert_success(self.run_installer("--dev", root=alternate))
        self.assertEqual((enabled / unit).resolve(), alternate / "config/systemd/user" / unit)
        self.assertEqual((enabled / "fuji-idle.service").readlink(), Path("../fuji-idle.service"))
        self.assertEqual((self.home / ".zshrc").resolve(), alternate / "config/zsh/.zshrc")
        self.assertEqual((self.config / "starship.toml").resolve(), alternate / "config/starship/starship.toml")
        self.assertFalse(list(self.home.rglob("*.bak.*")))

    def test_desktop_symlinks_configs_without_merging(self):
        self.cached_ports()
        qt = self.config / "qtengine"
        qt.mkdir(parents=True)
        legacy_menu = self.config / "menu"
        legacy_menu.symlink_to(ROOT.parent / "config/menu")
        (qt / "config.json").write_text('{"local": "replaced by managed configuration"}')
        (qt / "generated-data").write_text("keep")
        self.assert_success(self.run_bash('''
curl() { printf 'Unexpected download\\n' >&2; return 1; }
link_desktop_configs
retire_desktop_links
link_desktop_configs
retire_desktop_links
'''))
        self.assertEqual((self.config / "fuji").resolve(), ROOT / "shell")
        self.assertEqual((self.config / "xdg-desktop-portal/hyprland-portals.conf").resolve(),
                         ROOT / "shell/hyprland-portals.conf")
        for link in ("xdg-desktop-portal/portals/fuji.portal",
                     "dbus-1/services/org.freedesktop.impl.portal.desktop.fuji.service"):
            self.assertEqual((self.home / ".local/share" / link).resolve(), ROOT / "shell" / Path(link).name)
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
        self.assertEqual((self.data / "themes/Mountain").resolve(), self.cache / "gtk")
        self.assertEqual((self.data / "icons/Mountain").resolve(), self.cache / "icons")
        backup, = qt.glob("config.json.bak.*")
        self.assertIn("local", backup.read_text())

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

    def test_dry_run_does_not_write_download_or_activate(self):
        self.assert_success(self.run_bash(
            "prepare_desktop\nactivate_desktop\n", dry_run=True,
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
        pin = self.directory / "config/mountain/source.sh"
        pin.parent.mkdir(parents=True)
        pin.write_text((ROOT / "config/mountain/source.sh").read_text() +
                       f"\nMOUNTAIN_SHA256={hashlib.sha256(archive.read_bytes()).hexdigest()}\n")
        shutil.copy(ROOT / "config/mountain/LICENSE", pin.parent)
        self.env["TEST_ARCHIVE"] = str(archive)
        self.assert_success(self.run_bash('''
SOURCE=$PWD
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

    def test_wrong_mountain_checksum_prevents_extraction(self):
        result = self.run_bash('''
curl() { printf 'wrong archive' > "$archive"; }
install_mountain_ports
''')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("checksum mismatch", result.stderr)
        self.assertFalse((self.cache / "REVISION").exists())
        self.assertFalse((self.data / "icons/Mountain").is_symlink())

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
        self.assertIn("sudo systemctl enable NetworkManager.service bluetooth.service ly@tty1.service", commands)
        self.assertIn("systemctl --user enable fuji-bar.service", commands)
        self.assertIn("gsettings set org.gnome.desktop.interface font-name Inter 11", commands)
        for key, value in (("gtk-theme", "Mountain"), ("icon-theme", "Mountain"), ("color-scheme", "prefer-dark")):
            self.assertIn(f"gsettings set org.gnome.desktop.interface {key} {value}", commands)
        self.assertFalse(self.config.exists())

if __name__ == "__main__":
    unittest.main()
