import re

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
        legacy_content.symlink_to(ROOT.parent / "config/firefox/mountain-content.css")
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
