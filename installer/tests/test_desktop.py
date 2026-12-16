from support import ROOT, InstallerCase


class DesktopTests(InstallerCase):
    def test_desktop_symlinks_configs_and_firefox_files_without_merging(self):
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
        self.assert_success(self.run_bash("prepare_workstation_desktop\nprepare_workstation_desktop\n"))
        for profile in profiles:
            backup, = profile.glob("user.js.bak.*")
            self.assertEqual(backup.read_text(), "old managed preferences")
            self.assertEqual((profile / "user.js").resolve(), ROOT / "config/firefox/user.js")
            for name in ("userChrome.css", "userContent.css", "mountain-chrome.css"):
                self.assertEqual((profile / "chrome" / name).resolve(), ROOT / "config/firefox" / name)
            self.assertEqual((profile / "prefs.js").read_text(), "browser-owned preferences")
            self.assertEqual((profile / "extensions.json").read_text(), "browser-owned extension state")
        self.assertFalse(legacy_content.is_symlink())
        self.assertEqual(unmanaged_content.read_text(), "keep unrelated local stylesheet")
