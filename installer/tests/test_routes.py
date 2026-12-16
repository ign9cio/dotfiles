import json
import os
from pathlib import Path

from support import HOST, InstallerCase


class RoutesTests(InstallerCase):
    def setUp(self):
        super().setUp()
        directory = self.config / "tailscale"
        (directory / "hosts").mkdir(parents=True)
        self.shared = directory / "routes.conf"
        self.shared.write_text("app 443 http://127.0.0.1:3000\n")
        self.host = directory / "hosts" / (os.uname().nodename + ".conf")
        self.local = directory / "local.conf"
        self.live = Path(self.env["MOCK_SERVE_FILE"])

    def routes(self, command):
        return self.run_bash(f'"$REPO/bin/tailscale-routes" {command}')

    def test_merge_preview_apply_and_prune(self):
        self.host.write_text("music 8443 http://127.0.0.1:8000 # media")
        self.host.with_name("other-machine.conf").write_text("invalid")
        self.local.write_text("local 9443 http://127.0.0.1:8080")
        self.assertIn("music", self.routes("diff").stdout)
        self.assertFalse(self.live.exists())
        self.assert_success(self.routes("apply"))
        self.assertEqual(set(json.loads(self.live.read_text())["TCP"]), {"443", "8443", "9443"})
        self.assert_success(self.routes("apply"))
        self.assertEqual(len([c for c in self.commands() if c[0] == "sudo"]), 3)
        self.assertEqual(self.routes("diff").stdout, "")
        self.local.unlink()
        self.host.write_text("music 8443 http://127.0.0.1:8001")
        self.assert_success(self.routes("apply"))
        web = json.loads(self.live.read_text())["Web"]
        self.assertNotIn(HOST + ":9443", web)
        self.assertEqual(web[HOST + ":8443"]["Handlers"]["/"]["Proxy"], "http://127.0.0.1:8001")

    def test_external_and_drifted_routes_are_never_removed(self):
        self.assert_success(self.routes("apply"))
        config = json.loads(self.live.read_text())
        config["Web"][HOST + ":443"]["Handlers"]["/"]["Proxy"] = "http://127.0.0.1:3999"
        self.live.write_text(json.dumps(config))
        self.shared.write_text("")
        self.assertNotEqual(self.routes("apply").returncode, 0)
        self.env["XDG_STATE_HOME"] = str(self.directory / "new-state")
        self.shared.write_text("external 443 http://127.0.0.1:3999")
        self.assertIn("external", self.routes("apply").stdout)
        self.shared.write_text("")
        self.assert_success(self.routes("apply"))
        self.assertEqual(json.loads(self.live.read_text()), config)

    def test_invalid_overlays_prevent_all_mutations(self):
        for line in ("app 8443 http://127.0.0.1:3001", "other 443 http://127.0.0.1:3001",
                     "bad 65536 http://127.0.0.1:3001", "bad 80 http://example.org:3001",
                     "bad 80 http://127.0.0.1:3001/path", "bad 80 http://127.0.0.1:0",
                     "auth 8443 http://127.0.0.1:3001 invalid"):
            with self.subTest(line=line):
                self.local.write_text(line)
                self.assertNotEqual(self.routes("apply").returncode, 0)
                self.assertFalse(self.live.exists())

    def test_unavailable_backend_and_conflict_do_not_block_other_routes(self):
        self.shared.write_text("auth 443 http://127.0.0.1:3001 200:/health\n")
        self.host.write_text("occupied 8443 http://127.0.0.1:8000")
        self.local.write_text("music 9443 http://127.0.0.1:8096")
        self.env["MOCK_SERVE_CONFIG"] = '{"TCP":{"8443":{"TCPForward":"127.0.0.1:5000"}}}'
        result = self.routes("apply")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("auth: unexpected HTTP", result.stderr)
        self.assertIn("conflict", result.stdout)
        self.assertEqual(set(json.loads(self.live.read_text())["TCP"]), {"8443", "9443"})
        self.assertFalse(any(c[0] == "opencode" for c in self.commands()))
