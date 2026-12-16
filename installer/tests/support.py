import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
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
elif name == "pacman" and args[:2] == ["-Q", "--"]:
    installed = json.loads(os.environ.get("MOCK_INSTALLED_PACKAGES", "[]"))
    sys.exit(0 if args[2] in installed else 1)
elif name == "systemctl" and args == ["--user", "daemon-reload"]:
    sys.exit(int(os.environ.get("MOCK_NO_MANAGER", "0")))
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
    elif args == ["set", "--ssh=true"]:
        sys.exit(int(os.environ.get("MOCK_TAILSCALE_SSH_FAILURE", "0")))
    elif args == ["serve", "status", "--json"]:
        state = Path(os.environ["MOCK_SERVE_FILE"])
        print(state.read_text() if state.exists() else os.environ["MOCK_SERVE_CONFIG"])
    elif args[:2] == ["serve", "--bg"] and args[2].startswith("--https="):
        state = Path(os.environ["MOCK_SERVE_FILE"])
        config = json.loads(state.read_text() if state.exists() else os.environ["MOCK_SERVE_CONFIG"])
        port = args[2].split("=")[1]
        key = "dev.example.ts.net:" + port
        if args[4:] == ["off"]:
            del config["TCP"][port]
            del config["Web"][key]
        else:
            config.setdefault("TCP", {})[port] = {"HTTPS": True}
            config.setdefault("Web", {})[key] = {"Handlers": {"/": {"Proxy": args[3]}}}
        state.write_text(json.dumps(config))
    else:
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


class InstallerCase(unittest.TestCase):
    def setUp(self):
        base = "/tmp/opencode" if Path("/tmp/opencode").is_dir() else None
        self.temp = tempfile.TemporaryDirectory(dir=base)
        self.addCleanup(self.temp.cleanup)
        self.directory = Path(self.temp.name)
        self.home = self.directory / "different user's home"
        self.home.mkdir()
        self.config = self.home / ".config"
        self.data = self.home / ".local/share"
        self.bin = self.directory / "bin"
        self.bin.mkdir()
        self.log = self.directory / "commands.jsonl"
        mock = self.bin / "mock.py"
        mock.write_text(f"#!{sys.executable}\n" + MOCK)
        mock.chmod(0o755)
        for command in ("sudo", "pacman", "install", "Hyprland", "start-hyprland", "gsettings", "make", "gtk-update-icon-cache", "npm", "opencode", "tailscale",
                        "tailscaled", "systemctl", "loginctl", "curl", "chsh", "usermod", "ssh-agent"):
            (self.bin / command).symlink_to(mock)
        self.env = {
            **os.environ,
            "HOME": str(self.home),
            "XDG_CONFIG_HOME": str(self.home / ".config"),
            "XDG_DATA_HOME": str(self.home / ".local/share"),
            "XDG_STATE_HOME": str(self.home / ".local/state"),
            "XDG_CACHE_HOME": str(self.home / ".cache"),
            "PATH": f"{self.bin}:{os.environ['PATH']}",
            "USER": "not-the-real-user",
            "SUDO_USER": "also-not-the-real-user",
            "MOCK_LOG": str(self.log),
            "MOCK_PASSWORD_FILE": str(self.directory / "server-password"),
            "MOCK_TAILSCALE_STATE": json.dumps({"BackendState": "Running", "Self": {"ID": "test", "DNSName": HOST + "."}}),
            "MOCK_TAILSCALE_STATE_FILE": str(self.directory / "tailscale-state.json"),
            "MOCK_TAILSCALE_POST_UP_STATE": json.dumps({"BackendState": "Running", "Self": {"ID": "test", "DNSName": HOST + "."}}),
            "MOCK_SERVE_FILE": str(self.directory / "serve.json"),
            "MOCK_SERVE_CONFIG": "{}",
        }
        # Never pass a real developer credential to mocked commands or test logs.
        self.env.pop("OPENCODE_PASSWORD", None)

    def commands(self):
        return [json.loads(line) for line in self.log.read_text().splitlines()] if self.log.exists() else []

    def run_installer(self, *args, root=ROOT, answer=None):
        return subprocess.run(
            [root / "install", *args], cwd=self.directory,
            env=self.env, input=answer or "", capture_output=True, text=True, timeout=20,
        )

    def run_bash(self, code, stdin=subprocess.DEVNULL, *, dry_run=False):
        prelude = '''set -euo pipefail
DRY_RUN=$2
REPO=$1
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}"
source "$REPO/installer/lib/common.sh"
source "$REPO/installer/lib/links.sh"
source "$REPO/installer/lib/packages.sh"
source "$REPO/installer/lib/systemd.sh"
source "$REPO/installer/modules/terminal.sh"
source "$REPO/installer/modules/development.sh"
source "$REPO/installer/modules/applications.sh"
source "$REPO/installer/profiles/headless.sh"
'''
        return subprocess.run(
            ["bash", "-c", prelude + code, "test", str(ROOT), str(dry_run).lower()],
            cwd=self.directory, env=self.env, stdin=stdin, capture_output=True, text=True, timeout=20,
        )

    def assert_success(self, result):
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
