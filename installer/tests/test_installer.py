from support import ROOT, InstallerCase


class InstallerTests(InstallerCase):
    def test_help_has_no_side_effects(self):
        result = self.run_installer("-h")
        self.assert_success(result)
        self.assertEqual(result.stdout, self.run_installer("--help").stdout)
        self.assertNotIn("--service", result.stdout)
        for option in ("--full", "--headless", "--cleanup", "--dry-run"):
            self.assertIn(option, result.stdout)
        self.assertEqual(list(self.home.iterdir()), [])
        self.assertEqual(self.commands(), [])

    def test_invalid_options_fail_before_any_actions(self):
        for args in (("--unknown",), ("--service",), ("--service", "all"), ("--service=docker",),
                     ("--headless", "--service", "docker-notify"), ("--core", "--activate"), ("--headless", "--full")):
            with self.subTest(args=args):
                self.assertNotEqual(self.run_installer(*args).returncode, 0)
        self.assertEqual(list(self.home.iterdir()), [])
        self.assertEqual(self.commands(), [])

    def test_headless_prepares_shared_services_without_desktop(self):
        result = self.run_installer("--headless", "--dry-run")
        self.assert_success(result)
        self.assertIn("neovim", result.stdout)
        self.assertNotIn("@opencode/cli", result.stdout)
        self.assertIn("Linking bundled OpenCode skills.", result.stdout)
        self.assertIn(str(ROOT / "config/opencode/skills"), result.stdout)
        self.assertIn(".config/opencode/skills", result.stdout)
        self.assertIn("htop", result.stdout.split())
        for unwanted in ("hyprland", "waybar", "opencode-desktop", "wl-clipboard", "docker-notify",
                         "firefox", "discord", "fuji-workstation", "kitty", "gtk-update-icon-cache",
                         "bluez", "bluetooth.service", "pipewire-alsa", "pipewire-pulse",
                         "alsa-ucm-conf", "wireplumber.service"):
            self.assertNotIn(unwanted, result.stdout)
        transaction, = [line for line in result.stdout.splitlines() if "pacman -S" in line]
        self.assertTrue({"tailscale", "curl", "jq", "docker", "docker-compose",
                         "lazydocker", "neovim", "opencode"} <= set(transaction.split()))
        self.assertNotIn("openssh", transaction.split())
        self.assertIn("tailscale-routes apply", result.stdout)
        self.assertNotIn("git config --global", result.stdout)
        self.assertNotIn("pacman -R ", result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_default_installs_extensions_and_never_manages_htop_settings(self):
        self.assertEqual(self.run_installer("--dry-run").stdout, self.run_installer("--full", "--dry-run").stdout)
        for name in ("gtk/gtk-3.0/gtk.gresource", "icons/index.theme", "REVISION"):
            path = self.data / "dotfiles/mountain/4bd729ea9fc7521f0d3c10725bb12efc67f3334f" / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.touch()
        htop = self.config / "htop/htoprc"
        htop.parent.mkdir(parents=True)
        htop.write_text("keep")
        self.assert_success(self.run_installer())
        self.assertEqual(htop.read_text(), "keep")
        self.assertFalse(htop.is_symlink())
        for name in ("nvim", "zsh", "atuin", "zellij"):
            self.assertEqual((self.config / name).resolve(), ROOT / "config" / name)
        self.assertEqual((self.config / "hypr").resolve(), ROOT / "config/hypr")
        self.assertFalse((self.config / "fuji").is_symlink())
        transaction, = [cmd for cmd in self.commands() if cmd[0] == "pacman"]
        packages = set(transaction)
        self.assertEqual(len(transaction), len(packages))
        self.assertTrue({"htop", "opencode-desktop", "discord"} <= packages)
        self.assertTrue({"firefox", "kitty"} <= packages)
        self.assertFalse({"hyprland", "ly", "networkmanager", "uwsm", "bluez", "bluez-utils",
                          "alsa-ucm-conf", "pipewire", "pipewire-audio", "pipewire-alsa",
                          "pipewire-pulse", "wireplumber"} & packages)
        self.assertTrue({"docker", "tailscale"} <= packages)
        self.assertNotIn("openssh", packages)
        unmanaged_units = {"bluetooth.service", "pipewire.socket", "pipewire-pulse.socket",
                           "wireplumber.service"}
        for command in self.commands():
            if command[0] == "systemctl":
                self.assertFalse(unmanaged_units.intersection(command), command)
        self.assertTrue((self.config / "systemd/user/docker-notify.service").is_file())

    def test_headless_preserves_existing_local_skills_and_browser_profiles(self):
        profile = self.config / "mozilla/firefox/local"
        profile.mkdir(parents=True)
        (profile / "prefs.js").touch()
        skills = self.config / "opencode/skills"
        skills.mkdir(parents=True)
        (skills / "private").touch()
        (skills / "monitor-setup").symlink_to(ROOT / "config/opencode/skills/monitor-setup")
        (skills / "system-health").symlink_to(skills / "private")
        (skills / "dotfiles-config").mkdir()
        (skills / "github-setup").mkdir()
        for name in ("ssh-agent-key", "tailscale-routes"):
            (skills / name).symlink_to(ROOT / "config/opencode/skills" / name)
        self.assert_success(self.run_installer("--headless"))
        self.assertTrue((skills / "private").exists())
        for source in (ROOT / "config/opencode/skills").glob("*/SKILL.md"):
            self.assertEqual((skills / source.parent.name / "SKILL.md").resolve(), source)
        self.assertFalse((skills / "monitor-setup").is_symlink())
        self.assertTrue((skills / "system-health").samefile(skills / "private"))
        self.assertTrue((skills / "dotfiles-config").is_dir())
        self.assertTrue((skills / "github-setup").is_dir())
        self.assertFalse((skills / "ssh-agent-key").is_symlink())
        self.assertTrue((skills / "tailscale-routes").is_symlink())
        self.assertFalse((self.config / "htop").exists())
        self.assertFalse((self.config / "fuji-workstation").exists())
        self.assertEqual({unit.name for unit in (self.config / "systemd/user").iterdir()},
                         {"opencode.service", "ssh-agent.service", "ssh-add.service"})
        self.assertEqual(list(profile.iterdir()), [profile / "prefs.js"])

    def test_installer_links_preview_skill_without_changing_private_opencode_settings(self):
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
install_aur_manifest() { :; }
install_npm_manifest() { :; }
install_headless
'''
        self.assert_success(self.run_bash(code))
        self.assert_success(self.run_bash(code))
        self.assertTrue((config / "skills").is_symlink())
        self.assertEqual((config / "skills").resolve(), ROOT / "config/opencode/skills")
        self.assertFalse((config / "skills/dotfiles-config").exists())
        self.assertFalse((config / "skills/monitor-setup").exists())
        for name in ("github-setup", "ssh-agent-key"):
            self.assertFalse((config / "skills" / name).exists())
            self.assertTrue((ROOT / ".agents/skills" / name / "SKILL.md").is_file())
        for name in ("tailscale-ssh", "tailscale-routes"):
            self.assertTrue((config / "skills" / name / "SKILL.md").is_file())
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

    def test_shared_configs_leave_opencode_private_data_untouched(self):
        directory = self.config / "opencode"
        directory.mkdir(parents=True)
        server = directory / "opencode.json"
        server.write_text('{"providers": {"private": {}}}')
        auth = directory / "auth.json"
        auth.write_text("keep local data")
        (directory / "cli.json").write_text('{"theme": {"name": "old"}}')
        self.assert_success(self.run_bash("link_shared_configs\nlink_shared_configs\n"))
        self.assertFalse(directory.is_symlink())
        self.assertEqual((directory / "cli.json").resolve(), ROOT / "config/opencode/cli.json")
        self.assertEqual(
            (directory / "themes/mountain.json").resolve(), ROOT / "config/opencode/themes/mountain.json",
        )
        self.assertEqual(server.read_text(), '{"providers": {"private": {}}}')
        self.assertEqual(auth.read_text(), "keep local data")
        for name in ("glow.yml", "mountain.json"):
            self.assertEqual((self.config / "glow" / name).resolve(), ROOT / "config/glow" / name)
        backup, = directory.glob("cli.json.bak.*")
        self.assertEqual(backup.read_text(), '{"theme": {"name": "old"}}')

    def test_profiles_have_no_python_runtime_dependency(self):
        for manifest in (ROOT / "installer/packages").glob("*.txt"):
            packages = manifest.read_text().splitlines()
            self.assertNotIn("python", packages)

    def test_conflicting_file_is_backed_up_once_and_reruns_are_noops(self):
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
        backup, = dest.parent.glob("example.bak.*")
        self.assertEqual(backup.read_text(), "old settings")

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

    def test_conflicting_directory_is_preserved_including_external_links(self):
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
        backup, = dest.parent.glob("example.bak.*")
        self.assertEqual((backup / "old.txt").read_text(), "old settings")
        self.assertEqual((backup / "external-link").resolve(), outside)

    def test_directory_replacement_dry_run_preserves_existing_contents(self):
        source = self.directory / "source"
        source.mkdir()
        dest = self.home / "example"
        dest.mkdir()
        (dest / "keep.txt").write_text("keep this")
        self.env.update(TEST_SRC=str(source), TEST_DEST=str(dest))
        result = self.run_bash('create_symlink "$TEST_SRC" "$TEST_DEST"\n', dry_run=True)
        self.assert_success(result)
        self.assertIn("mv -T", result.stdout)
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
