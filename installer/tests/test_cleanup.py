import json

from support import InstallerCase


class CleanupTests(InstallerCase):
    def setUp(self):
        super().setUp()
        self.sessions = self.directory / "sessions"
        self.sessions.mkdir()
        for name in ("hyprland", "hyprland-uwsm", "fuji", "other"):
            (self.sessions / (name + ".desktop")).touch()
        self.env["MOCK_INSTALLED_PACKAGES"] = json.dumps(
            ["dolphin", "uwsm", "hyprland", "networkmanager", "network-manager-applet", "nm-connection-editor"]
        )

    def cleanup(self, answer, dry_run=False, conflict=False):
        self.env["ANSWER"] = answer
        self.env["CONFLICT"] = str(int(conflict))
        return self.run_bash('''
source "$REPO/installer/modules/cleanup.sh"
sudo() {
    if [[ $1 == pacman ]]; then return "$CONFLICT"; fi
    [[ $1 == rm && $4 == "$PWD/sessions/hyprland.desktop" ]] || exit 1
    "$@"
}
cleanup_desktop "$PWD/sessions" <<< "$ANSWER"
''', dry_run=dry_run)

    def test_preview_decline_and_dependency_failure_preserve_sessions(self):
        preview = self.cleanup("y", dry_run=True)
        self.assert_success(preview)
        self.assertIn("pacman -R --noconfirm -- dolphin network-manager-applet nm-connection-editor uwsm", preview.stdout)
        self.assertNotIn("networkmanager", preview.stdout)
        self.assert_success(self.cleanup("n"))
        self.assertNotEqual(self.cleanup("y", conflict=True).returncode, 0)
        self.assertEqual(len(list(self.sessions.iterdir())), 4)

    def test_one_confirmation_removes_only_stock_entries(self):
        self.assert_success(self.cleanup("yes"))
        self.assertEqual({p.name for p in self.sessions.iterdir()}, {"fuji.desktop", "other.desktop"})
        self.env["MOCK_INSTALLED_PACKAGES"] = "[]"
        self.assertIn("Nothing to clean up", self.cleanup("").stdout)

    def test_cleanup_requires_its_own_invocation_and_fuji_login(self):
        for option in ("--headless", "--full", "--service=docker"):
            self.assertNotEqual(self.run_installer("--cleanup", option).returncode, 0)
        self.assertFalse(self.commands())
        (self.sessions / "fuji.desktop").unlink()
        self.assertNotEqual(self.cleanup("yes").returncode, 0)
        self.assertTrue((self.sessions / "hyprland.desktop").exists())
