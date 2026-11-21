"""Cancellation must let the CLI reap children in separately owned groups."""
import importlib.util
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("ee_reference_smoke", ROOT / "scripts/ee_reference_smoke.py")
HARNESS = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(HARNESS)


@unittest.skipUnless(os.name == "posix", "Native harness uses Unix process groups")
class EeProcessTests(unittest.TestCase):
    def test_timeout_cooperatively_reaps_cli_separate_child_group(self):
        (ROOT / ".work").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="ee-process-", dir=ROOT / ".work") as name:
            work = Path(name)
            script = work / "synthetic-cli.py"
            pid_file = work / "owned-child.pid"
            script.write_text('''import os,signal,subprocess,sys,time
from pathlib import Path
child = None
def cancel(signum, frame):
    if child is not None:
        os.killpg(child.pid, signal.SIGTERM)
        child.wait()
    raise SystemExit(0)
signal.signal(signal.SIGINT, cancel)
child = subprocess.Popen([sys.executable, '-c', 'import time; time.sleep(30)'], start_new_session=True)
Path(sys.argv[1]).write_text(str(child.pid))
time.sleep(30)
''')
            child_pid = None
            try:
                with self.assertRaises(subprocess.TimeoutExpired):
                    HARNESS.bounded([sys.executable, str(script), str(pid_file)], work,
                                    {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "TMPDIR": str(work)},
                                    "timeout", 2)
                self.assertTrue(pid_file.exists(), "Synthetic CLI must have started its separate child")
                child_pid = int(pid_file.read_text())
                with self.assertRaises(ProcessLookupError, msg="CLI child must be reaped, not left running"):
                    os.kill(child_pid, 0)
            finally:
                # Also clean the deliberately failing old-controller run.
                if child_pid is None and pid_file.exists():
                    child_pid = int(pid_file.read_text())
                if child_pid is not None:
                    try:
                        os.killpg(child_pid, signal.SIGKILL)
                    except ProcessLookupError:
                        pass
                    deadline = time.monotonic() + 2
                    while time.monotonic() < deadline:
                        try:
                            os.kill(child_pid, 0)
                        except ProcessLookupError:
                            break
                        time.sleep(0.02)
                    else:
                        self.fail("Owned synthetic child was not cleaned up")

    def test_timeout_kill_has_finite_reap_and_group_record(self):
        with tempfile.TemporaryDirectory(prefix="ee-kill-", dir=ROOT / ".work") as name:
            work = Path(name)
            code = "import signal,time;signal.signal(signal.SIGINT,signal.SIG_IGN);signal.signal(signal.SIGTERM,signal.SIG_IGN);time.sleep(30)"
            started = time.monotonic()
            with self.assertRaises(subprocess.TimeoutExpired):
                HARNESS.bounded([sys.executable, "-c", code], work,
                                {"PATH": "/usr/bin:/bin"}, "kill", 1)
            self.assertLess(time.monotonic() - started, 12)
            record = json.loads((work / "kill-process.json").read_text())
            self.assertTrue(record["reaped"] and record["group_absent"] and record["forced_kill"])
            self.assertEqual(record["exit"], -signal.SIGKILL)
            with self.assertRaises(ProcessLookupError):
                os.killpg(record["pgid"], 0)

    def test_normal_exit_records_reaped_group(self):
        with tempfile.TemporaryDirectory(prefix="ee-normal-", dir=ROOT / ".work") as name:
            work = Path(name)
            output = HARNESS.bounded([sys.executable, "-c", "print('own process')"], work,
                                     {"PATH": "/usr/bin:/bin"}, "normal", 5, cwd=work)
            self.assertEqual(output, "own process\n")
            record = json.loads((work / "normal-process.json").read_text())
            self.assertTrue(record["reaped"] and record["group_absent"])
            self.assertFalse(record["forced_kill"])


if __name__ == "__main__":
    unittest.main()
