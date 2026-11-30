import json
import os
from pathlib import Path
import pty
import select
import shlex
import stat
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
INSTALL = ROOT / "install"
HOST = "dev.example.ts.net"
TARGET = "http://127.0.0.1:49374"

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


class InstallerTests(unittest.TestCase):
    def setUp(self):
        base = "/tmp/opencode" if Path("/tmp/opencode").is_dir() else None
        self.temp = tempfile.TemporaryDirectory(dir=base)
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)
        self.home = self.directory / "different user's home"
        self.home.mkdir()
        self.bin = self.directory / "bin"
        self.bin.mkdir()
        self.log = self.directory / "commands.jsonl"
        mock = self.bin / "mock.py"
        mock.write_text(f"#!{sys.executable}\n" + MOCK)
        mock.chmod(0o755)
        for command in ("sudo", "pacman", "npm", "opencode", "tailscale", "tailscaled", "systemctl", "loginctl", "curl", "chsh", "usermod"):
            (self.bin / command).symlink_to(mock)
        self.env = {
            **os.environ,
            "HOME": str(self.home),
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

    def run_bash(self, code, stdin=subprocess.DEVNULL):
        prelude = '''set -euo pipefail
DRY_RUN=false
INSTALL_DIR=$1
DOTFILES_REPO=$2
CONFIG_DIR="$HOME/.config"
source "$INSTALL_DIR/lib/common.sh"
'''
        return subprocess.run(
            ["bash", "-c", prelude + code, "test", str(INSTALL), str(ROOT)],
            cwd=self.directory, env=self.env, stdin=stdin, capture_output=True, text=True, timeout=20,
        )

    def assert_success(self, result):
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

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
        for unwanted in ("hyprland", "waybar", "dbeaver", "wl-clipboard", "docker", "systemctl"):
            self.assertNotIn(unwanted, result.stdout)
        # The core skill's name includes tailscale; installing its Markdown is
        # not the same as preparing or activating the optional network service.
        self.assertNotIn("tailscale curl jq", result.stdout)
        self.assertNotIn("tailscale serve", result.stdout)
        self.assertNotIn("git config --global", result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_core_setup_and_manifests_live_in_core_directory(self):
        for name in ("install.sh", "packages_pacman.txt", "packages_yay.txt",
                     "packages_npm.txt", "unnecessary_packages.txt"):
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
            "cli.json": '{"theme":"keep-this-theme"}',
            "service.json": '{"password":"fake-test-password"}',
        }
        for filename, content in settings.items():
            (config / filename).write_text(content)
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
        self.assertEqual(auth.read_text(), '{"provider":"fake-test-credential"}')
        self.assertEqual(list(config.glob("skills.bak.*")), [])
        self.assertFalse(any(command[0] in ("opencode", "tailscale", "systemctl", "loginctl")
                             for command in self.commands()))

    def test_desktop_is_independent_and_not_activated_by_default(self):
        result = self.run_installer("--desktop", "--dry-run")
        self.assert_success(result)
        self.assertIn("hyprland", result.stdout)
        self.assertIn("brave-bin", result.stdout)
        self.assertNotIn("neovim", result.stdout)
        self.assertNotIn("systemctl", result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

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
        self.assertIn("systemctl --user enable waybar.service", result.stdout)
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
        self.assertFalse((units / "waybar.service").exists())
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

    def test_conflicting_config_is_backed_up_and_reruns_are_noops(self):
        source = self.directory / "source"
        source.mkdir()
        dest = self.home / ".config/example"
        dest.mkdir(parents=True)
        (dest / "important.txt").write_text("keep this")
        self.env.update(TEST_SRC=str(source), TEST_DEST=str(dest))
        code = 'create_symlink "$TEST_SRC" "$TEST_DEST"\n'
        self.assert_success(self.run_bash(code))
        self.assert_success(self.run_bash(code))
        self.assertEqual(dest.resolve(), source)
        backups = list(dest.parent.glob("example.bak.*"))
        self.assertEqual(len(backups), 1)
        self.assertEqual((backups[0] / "important.txt").read_text(), "keep this")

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
