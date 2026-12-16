import json
import os
from pathlib import Path
import pty
import select
import shlex
import stat
import subprocess
import unittest

from support import HOST, ROOT, TARGET, InstallerCase


class ServicesTests(InstallerCase):
    def test_profile_activation_respects_graphical_scope_and_explicit_targets(self):
        full = self.run_installer("--dry-run")
        headless = self.run_installer("--headless", "--dry-run")
        targeted = self.run_installer("--full", "--service", "docker", "--dry-run")
        for result in (full, headless, targeted):
            self.assert_success(result)
            self.assertEqual(result.stdout.count("systemctl --user daemon-reload"), 1)
            self.assertEqual(result.stdout.count("enable --now docker.service"), 1)
        self.assertIn("enable docker-notify.service", full.stdout)
        self.assertNotIn("docker-notify", headless.stdout)
        self.assertIn("tailscale serve", headless.stdout)
        self.assertNotIn("tailscale serve", targeted.stdout)
        self.assertNotIn("enable --now ssh-agent", targeted.stdout)

    def test_all_services_are_deduplicated_and_do_not_select_profiles(self):
        result = self.run_installer("--service", "all", "--service=docker", "--service", "all", "--dry-run")
        self.assert_success(result)
        self.assertEqual(result.stdout.count("docker docker-compose lazydocker"), 1)
        self.assertNotIn("@opencode/cli", result.stdout)
        self.assertIn("openssh", result.stdout)
        self.assertIn("tailscale curl jq", result.stdout)
        self.assertNotIn("npm install", result.stdout)
        for unwanted in ("neovim", "hyprland", "waybar", "pnpm", "tree-sitter-cli"):
            self.assertNotIn(unwanted, result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_combined_dry_run_has_one_upgrade_and_explicit_activation(self):
        result = self.run_installer("--full", "--service", "all", "--dry-run")
        self.assert_success(result)
        self.assertEqual(result.stdout.count("pacman -Syu"), 1)
        self.assertEqual(result.stdout.count("@opencode/cli@2.2.7"), 1)
        self.assertIn("systemctl --user enable --now ssh-agent.service", result.stdout)
        self.assertIn("fuji-bar.service", result.stdout)
        self.assertNotIn("systemctl --user enable waybar.service", result.stdout)
        self.assertNotIn("gamepad", result.stdout)
        self.assertNotIn("enable --now ssh-add", result.stdout)
        self.assertIn("tailscale serve --bg --https=443", result.stdout)
        self.assertNotIn("tailscale funnel", result.stdout)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    @unittest.skipIf(os.geteuid() == 0, "Real preparation correctly rejects root")
    def test_preparation_links_only_selected_units_and_activates(self):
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
        self.assertTrue(Path(self.env["MOCK_PASSWORD_FILE"]).exists())
        self.assertFalse(any(command[0] == "npm" for command in self.commands()))
        self.assertIn(["systemctl", "--user", "enable", "--now", "ssh-agent.service"], self.commands())

    def test_sign_in_pending_does_not_abort_later_services(self):
        self.env["MOCK_TAILSCALE_STATE"] = json.dumps({"BackendState": "NeedsLogin"})
        result = self.run_installer("--service", "opencode-tailscale", "--service", "docker-notify")
        self.assertEqual(result.returncode, 2, result.stderr)
        self.assertIn("Pending: ./install --service opencode-tailscale", result.stderr)
        self.assertIn(["systemctl", "--user", "enable", "docker-notify.service"], self.commands())

    def test_missing_user_manager_leaves_user_units_pending(self):
        self.env["MOCK_NO_MANAGER"] = "1"
        result = self.run_installer("--service", "all")
        self.assertEqual(result.returncode, 2, result.stderr)
        for service in ("opencode-tailscale", "ssh-agent"):
            self.assertIn(f"Pending: ./install --service {service}", result.stderr)
        self.assertIn(["systemctl", "enable", "--now", "docker.service"], self.commands())
        self.assertFalse(any(cmd[0] == "tailscale" for cmd in self.commands()))

    def test_matching_service_stays_running(self):
        self.env["MOCK_OPENCODE_SETTINGS"] = json.dumps({"hostname": "127.0.0.1", "port": "49374"})
        self.assert_success(self.activate_opencode())
        self.assertNotIn(["opencode", "service", "stop"], self.commands())
        self.assertNotIn(["systemctl", "--user", "stop", "opencode.service"], self.commands())

    def test_opencode_service_requires_cli_before_preparing_dependencies(self):
        result = self.run_bash('''
source "$REPO/installer/services/opencode-tailscale.sh"
command() {
    if [[ "$*" == "-v opencode" ]]; then
        return 1
    fi
    builtin command "$@"
}
opencode_tailscale_prepare
''')
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("OpenCode V2 CLI required", result.stderr)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def test_opencode_service_dry_run_allows_cli_to_be_installed_later(self):
        result = self.run_bash('''
source "$REPO/installer/services/opencode-tailscale.sh"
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
        result = self.run_bash('source "$REPO/installer/services/opencode-tailscale.sh"\nopencode_tailscale_prepare\n')
        self.assert_success(result)
        self.assertIn(["pacman", "-Syu", "--needed", "--noconfirm", "tailscale", "curl", "jq"], self.commands())
        self.assertFalse(any(command[0] in ("curl", "systemctl", "tailscale") for command in self.commands()))

    def test_tailscale_preparation_checks_daemon_was_installed(self):
        result = self.run_bash('''
source "$REPO/installer/services/opencode-tailscale.sh"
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

    def test_unmanaged_environment_is_preserved(self):
        file = self.home / ".config/dotfiles/opencode.env"
        file.parent.mkdir(parents=True)
        file.write_text("keep this local file")
        result = self.run_bash('source "$REPO/installer/services/opencode-tailscale.sh"\nopencode_write_environment\n')
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(file.read_text(), "keep this local file")

    def test_environment_file_symlink_is_not_followed(self):
        original = self.directory / "original.env"
        original.write_text("# Managed by dotfiles: OpenCode service PATH\nkeep this")
        file = self.home / ".config/dotfiles/opencode.env"
        file.parent.mkdir(parents=True)
        file.symlink_to(original)
        result = self.run_bash('source "$REPO/installer/services/opencode-tailscale.sh"\nopencode_write_environment\n')
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(original.read_text(), "# Managed by dotfiles: OpenCode service PATH\nkeep this")

    def test_docker_privileges_use_actual_account_not_environment_username(self):
        result = self.run_bash('''
source "$REPO/installer/services/docker.sh"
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
source "$REPO/installer/services/opencode-tailscale.sh"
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
        return self.run_bash('source "$REPO/installer/services/opencode-tailscale.sh"\nopencode_tailscale_activate\n', stdin=stdin)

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
        result = self.run_bash('source "$REPO/installer/services/opencode-tailscale.sh"\nset -x\nopencode_tailscale_activate\n')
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
        result = self.run_installer("--service", "opencode-tailscale", "--dry-run")
        self.assert_success(result)
        self.assertNotIn("SECRET_MARKER", result.stdout + result.stderr)
        self.assertEqual(self.commands(), [])
        self.assertEqual(list(self.home.iterdir()), [])

    def prompt_password(self, responses):
        master, slave = pty.openpty()
        code = '''set -euo pipefail
REPO=$1
source "$REPO/installer/lib/common.sh"
source "$REPO/installer/services/opencode-tailscale.sh"
password=$(opencode_read_password)
[[ "$password" == "${EXPECTED_PASSWORD:-}" ]]
'''
        process = subprocess.Popen(
            ["bash", "-c", code, "test", str(ROOT)], cwd=self.directory, env=self.env,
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
