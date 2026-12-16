from support import ROOT, InstallerCase


class SessionTests(InstallerCase):
    def test_no_hyprland_stops_before_mutation(self):
        result = self.run_bash('''
source "$REPO/installer/modules/session.sh"
command() { if [[ $2 == Hyprland ]]; then return 1; fi; builtin command "$@"; }
check_session
''')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Install Hyprland first", result.stderr)
        self.assertFalse(self.commands())

    def test_decline_preserves_existing_config_before_package_changes(self):
        config = self.config / "hypr"
        config.mkdir(parents=True)
        (config / "local.lua").write_text("keep")
        result = self.run_installer(answer="n\n")
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(self.commands())
        self.assertEqual((config / "local.lua").read_text(), "keep")

    def test_session_rerun_preserves_user_files_and_retires_old_target(self):
        units = self.config / "systemd/user"
        units.mkdir(parents=True)
        target = units / "hyprland-session.target"
        target.symlink_to(ROOT / "fuji/integration/systemd/hyprland-session.target")
        portal = self.config / "xdg-desktop-portal/hyprland-portals.conf"
        portal.parent.mkdir()
        portal.write_text("keep")
        config = self.config / "hypr"
        config.mkdir()
        (config / "local.lua").write_text("original")
        result = self.run_bash('''
source "$REPO/installer/modules/session.sh"
check_session <<< yes
install_session
check_session
install_session
''')
        self.assert_success(result)
        self.assertFalse(target.is_symlink())
        self.assertTrue((units / "fuji-session.target").is_file())
        self.assertEqual(portal.read_text(), "keep")
        backup, = self.config.glob("hypr.bak.*")
        self.assertEqual((backup / "local.lua").read_text(), "original")
        self.assertEqual(config.resolve(), ROOT / "config/hypr")
        self.assertIn("/usr/share/wayland-sessions/fuji.desktop",
                      [cmd[-1] for cmd in self.commands() if cmd[0] == "install"])
