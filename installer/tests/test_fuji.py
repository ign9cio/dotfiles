import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
INSTALL = ROOT / "installer/lib"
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
        for command in ("sudo", "pacman", "make", "gtk-update-icon-cache", "usermod", "systemctl", "curl",
                        "gsettings", "npm", "opencode", "tailscale", "tailscaled"):
            (self.bin / command).symlink_to(mock)
        self.env = {
            **os.environ,
            "HOME": str(self.home),
            "XDG_CONFIG_HOME": str(self.home / ".config"),
            "XDG_DATA_HOME": str(self.home / ".local/share"),
            "XDG_STATE_HOME": str(self.home / ".local/state"),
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
REPO=$ROOT
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}"
source "$INSTALL_DIR/common.sh"
source "$INSTALL_DIR/links.sh"
source "$REPO/installer/modules/desktop.sh"
source "$REPO/installer/modules/appearance.sh"
source "$REPO/installer/modules/fuji.sh"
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

    def test_full_plan_leaves_hardware_and_os_installation_to_arch(self):
        result = self.run_installer("--dry-run")
        self.assert_success(result)
        for required in ("hyprland", "ly", "firefox", "inter-font", "ttf-firacode-nerd",
                         "noto-fonts-cjk", "noto-fonts-emoji", "ttf-liberation", "kitty", "starship", "zsh"):
            self.assertIn(required, result.stdout.split())
        for unwanted in ("nvidia", "nouveau", "vulkan-", "pacstrap", "mkinitcpio", "bootctl", "pacman -U"):
            self.assertNotIn(unwanted, result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_full_install_installs_dependencies_before_building(self):
        self.cached_ports()
        self.assert_success(self.run_installer())
        commands = self.commands()
        self.assertFalse(any(command[:2] == ["pacman", "-R"] for command in commands))
        build = commands.index(["make", "-s", "-C", str(ROOT / "fuji"), "build"])
        packages = {arg for cmd in commands[:build] if cmd[0] == "pacman" for arg in cmd}
        self.assertTrue({"networkmanager", "libnm", "libpulse", "upower", "playerctl",
                         "xdg-desktop-portal", "xdg-desktop-portal-gtk", "xdg-desktop-portal-hyprland",
                          "json-glib", "libdbusmenu-gtk3", "wayland", "polkit",
                          "hyprlock", "hypridle", "gtk-layer-shell", "gtk3", "libwireplumber"} <= packages)
        for unit in ("fuji-auth", "fuji-clipboard", "fuji-idle", "fuji-bar", "fuji-modes",
                     "fuji-panels", "xdg-desktop-portal-fuji"):
            self.assertEqual((self.config / f"systemd/user/{unit}.service").resolve(),
                             ROOT / f"fuji/integration/systemd/{unit}.service")

    def test_switching_checkout_retargets_enabled_units_and_defaults(self):
        self.cached_ports()
        self.assert_success(self.run_installer())
        units = self.config / "systemd/user"
        enabled = units / "graphical-session.target.wants"
        enabled.mkdir()
        unit = "fuji-bar.service"
        (enabled / unit).symlink_to((units / unit).resolve())
        (enabled / "fuji-idle.service").symlink_to("../fuji-idle.service")
        alternate = self.directory / "new checkout"
        shutil.copytree(ROOT, alternate, ignore=shutil.ignore_patterns(".git"))
        self.assert_success(self.run_installer(root=alternate))
        self.assertEqual((enabled / unit).resolve(), alternate / "fuji/integration/systemd" / unit)
        self.assertEqual((enabled / "fuji-idle.service").readlink(), Path("../fuji-idle.service"))
        self.assertEqual((self.home / ".zshrc").resolve(), alternate / "config/zsh/.zshrc")
        self.assertEqual((self.config / "starship.toml").resolve(), alternate / "config/starship/starship.toml")
        self.assertFalse(list(self.home.rglob("*.bak.*")))

    def test_only_known_legacy_desktop_links_are_retired(self):
        self.cached_ports()
        self.config.mkdir()
        legacy = self.config / "fuji"
        legacy.symlink_to(ROOT / "fuji/shell")
        extension = self.config / "fuji-workstation"
        extension.symlink_to(ROOT / "workstation/config/hypr")
        self.assert_success(self.run_bash("prepare_desktop"))
        self.assertFalse(legacy.is_symlink())
        self.assertFalse(extension.is_symlink())
        legacy.symlink_to(self.home / "custom")
        self.assert_success(self.run_bash("prepare_desktop"))
        self.assertEqual(legacy.readlink(), self.home / "custom")

    def test_desktop_symlinks_configs_without_merging(self):
        self.cached_ports()
        qt = self.config / "qtengine"
        qt.mkdir(parents=True)
        legacy_menu = self.config / "menu"
        legacy_menu.symlink_to(ROOT / "config/menu")
        (qt / "config.json").write_text('{"local": "replaced by managed configuration"}')
        (qt / "generated-data").write_text("keep")
        self.assert_success(self.run_bash('''
curl() { printf 'Unexpected download\\n' >&2; return 1; }
link_desktop_configs
link_desktop_configs
'''))
        self.assertEqual((self.data / "fuji").resolve(), ROOT / "fuji")
        self.assertEqual((self.config / "xdg-desktop-portal/hyprland-portals.conf").resolve(),
                         ROOT / "fuji/integration/portal/hyprland-portals.conf")
        for link, folder in (("xdg-desktop-portal/portals/fuji.portal", "portal"),
                             ("dbus-1/services/org.freedesktop.impl.portal.desktop.fuji.service", "dbus")):
            self.assertEqual((self.data / link).resolve(), ROOT / "fuji/integration" / folder / Path(link).name)
        wallpaper = (self.config / "hypr/hyprpaper.conf").read_text()
        startup_print = re.search(r"^\s*path = (.+)$", wallpaper, re.M).group(1)
        self.assertTrue((self.home / startup_print.removeprefix("~/")).is_file())
        art = self.data / "fuji"
        for asset in ("Makefile", "integration/session/hyprlock.conf", "integration/session/hypridle.conf",
                      "resources/logos/mountain-symbolic.svg", "integration/dbus/notifications.xml"):
            self.assertTrue((art / asset).is_file(), asset)
        self.assertEqual((self.data / "dbus-1/services/local.fuji.Panels.service").resolve(),
                         art.resolve() / "integration/dbus/local.fuji.Panels.service")
        themes = [line.split()[0] for line in (art / "resources/catalog").read_text().splitlines()]
        self.assertIn("first-light", themes)
        self.assertCountEqual(themes, [image.stem for image in (art / "resources/wallpapers").glob("*.jpg")])
        self.assertEqual((self.data / "fonts/FujiStatus.ttf").resolve(), art.resolve() / "resources/fonts/FujiStatus.ttf")
        for helper in ("scripts/fuji", "scripts/interface-font", "scripts/level", "scripts/reload", "scripts/screenshot"):
            self.assertTrue(os.access(art / helper, os.X_OK), helper)
        for version in ("3.0", "4.0"):
            for name in ("gtk.css", "settings.ini"):
                self.assertEqual(
                    (self.config / f"gtk-{version}" / name).resolve(), ROOT / f"config/gtk-{version}" / name,
                )
            self.assertEqual(
                (self.config / f"gtk-{version}/mountain-widgets.css").resolve(),
                ROOT / "installer/resources/mountain/mountain-widgets.css",
            )
        self.assertEqual((qt / "config.json").resolve(), ROOT / "config/qtengine/config.json")
        self.assertEqual((qt / "generated-data").read_text(), "keep")
        self.assertEqual(legacy_menu.readlink(), ROOT / "config/menu")
        self.assertEqual((self.data / "themes/Mountain").resolve(), self.cache / "gtk")
        self.assertEqual((self.data / "icons/Mountain").resolve(), self.cache / "icons")
        backup, = qt.glob("config.json.bak.*")
        self.assertIn("local", backup.read_text())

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
        pin = self.directory / "installer/resources/mountain/source.sh"
        pin.parent.mkdir(parents=True)
        pin.write_text((ROOT / "installer/resources/mountain/source.sh").read_text() +
                       f"\nMOUNTAIN_SHA256={hashlib.sha256(archive.read_bytes()).hexdigest()}\n")
        shutil.copy(ROOT / "installer/resources/mountain/LICENSE", pin.parent)
        self.env["TEST_ARCHIVE"] = str(archive)
        self.assert_success(self.run_bash('''
REPO=$PWD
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

    def test_activation_preserves_restored_interface_font(self):
        font = self.home / ".local/state/fuji/font"
        font.parent.mkdir(parents=True)
        font.write_text("120 Open Sans\n")
        self.assert_success(self.run_bash("apply_desktop_preferences"))
        self.assertFalse(any("font-name" in args for args in self.commands()))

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
