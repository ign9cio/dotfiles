"""Test the live graphics startup policy without starting Cage or a session."""
from pathlib import Path
import subprocess
import tempfile
import unittest


LOGIN = Path(__file__).resolve().parents[1] / "live/live.bash"


class LiveTests(unittest.TestCase):
    def launch(self, error="", retry_status="0"):
        with tempfile.TemporaryDirectory() as directory:
            result = subprocess.run(
                ["bash", "-c", """
                tty() { echo 'not a live console'; }
                default_error=$3
                retry_status=$4
                source "$1"
                cage() {
                    echo "${WLR_RENDERER:-default}"
                    if [[ ${WLR_RENDERER:-} == pixman ]]; then
                        echo 'Pixman attempt' >&2
                        return "$retry_status"
                    fi
                    if [[ -n $default_error ]]; then
                        echo "$default_error" >&2
                        return 1
                    fi
                }
                unset WLR_RENDERER
                fuji_install_graphical "$2/fuji-cage.log"
                """, "bash", str(LOGIN), directory, error, retry_status],
                capture_output=True, text=True, check=False,
            )
            logs = {path.name: path.read_text().strip() for path in Path(directory).glob("*.log")}
        return result, logs

    def test_retry_renderer_failure_once_and_keep_both_logs(self):
        error = "Unable to create the wlroots renderer"
        result, logs = self.launch(error, retry_status="1")
        self.assertEqual(result.returncode, 1)
        default, notice, retry = result.stdout.splitlines()
        self.assertEqual((default, retry), ("default", "pixman"))
        self.assertIn("software rendering", notice)
        self.assertEqual(logs, {"fuji-cage.log": error, "fuji-cage-pixman.log": "Pixman attempt"})
        self.assertEqual(self.launch(error)[0].returncode, 0)

    def test_no_retry_on_success_or_unrelated_failure(self):
        for error, status in (("", 0), ("Installer exited", 1)):
            with self.subTest(error=error):
                result, logs = self.launch(error)
                self.assertEqual(result.returncode, status)
                self.assertEqual(result.stdout.strip(), "default")
                self.assertEqual(logs, {"fuji-cage.log": error})
