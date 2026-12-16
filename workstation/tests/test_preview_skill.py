from pathlib import Path
import re
import subprocess
import unittest
from urllib.parse import urlsplit


ROOT = Path(__file__).resolve().parents[1]
SKILL = ROOT / "config/opencode/skills/tailscale-preview"


class PreviewSkillTests(unittest.TestCase):
    """Packaging checks, not proof of an agent's runtime preview behavior."""

    def test_skill_has_discoverable_metadata(self):
        content = (SKILL / "SKILL.md").read_text()
        metadata = content.split("---", 2)[1]
        self.assertRegex(metadata, r"(?m)^name: tailscale-preview$")
        self.assertRegex(metadata, r"(?m)^description: .+")
        self.assertNotIn("autoinvoke: false", metadata)
        self.assertLessEqual(len(SKILL.name), 64)
        self.assertRegex(SKILL.name, r"^[a-z0-9]+(-[a-z0-9]+)*$")

    def test_all_local_references_exist_and_are_reachable_from_the_skill(self):
        visited = set()
        pending = [SKILL / "SKILL.md"]
        while pending:
            path = pending.pop()
            if path in visited:
                continue
            visited.add(path)
            for link in re.findall(r"\[[^\]]+\]\(([^)]+)\)", path.read_text()):
                url = urlsplit(link)
                if url.scheme or not url.path:
                    continue
                target = (path.parent / url.path).resolve()
                with self.subTest(source=path, link=link):
                    self.assertTrue(target.is_relative_to(SKILL))
                    self.assertTrue(target.is_file())
                if target.suffix == ".md":
                    pending.append(target)
        self.assertEqual(visited, set(SKILL.rglob("*.md")))

    def test_angular_preparation_includes_both_verified_reference_prs(self):
        content = (SKILL / "references/angular.md").read_text()
        for url in (
            "https://github.com/PrincipiaLab/Backoffice-as-a-Service/pull/129",
            "https://github.com/ig-peralta/LazyFinance/pull/60",
        ):
            with self.subTest(url=url):
                self.assertIn(url, content)

    def test_setup_and_usage_are_documented(self):
        overview = (ROOT.parent / "README.md").read_text()
        guide = (ROOT / "docs/opencode.md").read_text()
        self.assertIn("workstation/docs/opencode.md#project-preview-skill", overview)
        self.assertIn("docs/opencode.md#project-preview-skill", (ROOT / "README.md").read_text())
        self.assertIn("## Project preview skill", guide)
        self.assertIn("@tailscale-preview", guide)
        self.assertIn("config/opencode/skills/tailscale-preview", guide)

    def test_operator_preflight_documents_read_only_checks_and_both_manual_choices(self):
        skill = (SKILL / "SKILL.md").read_text()
        guide = (SKILL / "references/serving.md").read_text()
        self.assertIn("references/serving.md#operator-permission-preflight", skill)
        for command in (
            "id -un",
            "tailscale get --json operator",
            "tailscale debug prefs | jq '{OperatorUser}'",
            'sudo tailscale set --operator="$(id -un)"',
            'sudo tailscale serve --https="$https_port" "$target"',
            'sudo tailscale serve --bg --https="$https_port" "$target"',
            'sudo tailscale serve --bg --https="$https_port" "$target" off',
        ):
            with self.subTest(command=command):
                self.assertIn(command, guide)
        self.assertIn("Never execute these sudo commands from the skill", guide)
        self.assertIn("not unresolved placeholders", guide)

    def test_documented_bash_examples_parse_without_executing_them(self):
        for path in [*SKILL.rglob("*.md"), ROOT / "README.md", *(ROOT / "docs").glob("*.md")]:
            examples = re.findall(
                r"^[ \t]*```bash\n(.*?)^[ \t]*```[ \t]*$",
                path.read_text(), re.M | re.S,
            )
            for index, example in enumerate(examples):
                with self.subTest(path=path, example=index):
                    result = subprocess.run(
                        ["bash", "-n"], input=example, text=True,
                        capture_output=True, timeout=5,
                    )
                    self.assertEqual(result.returncode, 0, result.stderr)
