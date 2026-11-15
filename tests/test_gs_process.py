"""The GS supervisor must reap a child even when its own wait is cancelled."""
import importlib.util
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[1]
MODULE = ROOT / "scripts/gs_smoke.py"
SPEC = importlib.util.spec_from_file_location("gs_smoke", MODULE)
HARNESS = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(HARNESS)


@unittest.skipUnless(os.name == "posix", "GS harness uses Unix process groups")
class GsProcessTests(unittest.TestCase):
    def test_completed_leader_leaves_no_live_group_member(self):
        (ROOT / ".work").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="gs-descendant-", dir=ROOT / ".work") as name:
            work = Path(name)
            pid_file = work / "owned-child.pid"
            leaf = "import signal,time; signal.signal(signal.SIGTERM,signal.SIG_IGN); time.sleep(90)"
            leader = ("import subprocess,sys; from pathlib import Path; "
                      "child=subprocess.Popen([sys.executable,'-c',sys.argv[1]]); "
                      "Path(sys.argv[2]).write_text(str(child.pid))")
            try:
                HARNESS.bounded([sys.executable, "-c", leader, leaf, str(pid_file)],
                                cwd=work, env={"PATH": "/usr/bin:/bin"}, log=work / "leader.log", timeout=5)
                self.assertTrue(pid_file.exists())
                child_pid = int(pid_file.read_text())
                deadline = time.monotonic() + 2
                while time.monotonic() < deadline:
                    try:
                        os.kill(child_pid, 0)
                    except ProcessLookupError:
                        break
                    time.sleep(0.02)
                else:
                    self.fail("Completed leader left its process-group member alive")
            finally:
                if pid_file.exists():
                    try:
                        os.kill(int(pid_file.read_text()), signal.SIGKILL)
                    except ProcessLookupError:
                        pass

    def test_cancelled_wrapper_reaps_its_separate_child_group(self):
        (ROOT / ".work").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="gs-process-", dir=ROOT / ".work") as name:
            work = Path(name)
            pid_file = work / "owned-child.pid"
            worker = work / "worker.py"
            worker.write_text('''import importlib.util,signal,sys
from pathlib import Path
module,work,pidfile=sys.argv[1:]
spec=importlib.util.spec_from_file_location('gs_smoke',module)
harness=importlib.util.module_from_spec(spec);spec.loader.exec_module(harness)
def cancel(signum,frame): raise SystemExit(128+signum)
signal.signal(signal.SIGTERM,cancel)
child="import os,sys,time; from pathlib import Path; Path(sys.argv[1]).write_text(str(os.getpid())); time.sleep(90)"
harness.bounded([sys.executable,'-c',child,pidfile],cwd=Path(work),env={'PATH':'/usr/bin:/bin'},log=Path(work)/'child.log',timeout=60)
''')
            env = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "TMPDIR": str(work)}
            wrapper = subprocess.Popen([sys.executable, str(worker), str(MODULE), str(work), str(pid_file)],
                                       env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                       start_new_session=True)
            child_pid = None
            try:
                deadline = time.monotonic() + 5
                while not pid_file.exists() and time.monotonic() < deadline:
                    if wrapper.poll() is not None:
                        self.fail("Supervisor ended before its child was ready")
                    time.sleep(0.02)
                self.assertTrue(pid_file.exists(), "Owned child did not become ready")
                child_pid = int(pid_file.read_text())
                os.kill(wrapper.pid, signal.SIGTERM)
                self.assertEqual(wrapper.wait(timeout=6), 128 + signal.SIGTERM)
                with self.assertRaises(ProcessLookupError, msg="Cancelled supervisor must reap its child"):
                    os.kill(child_pid, 0)
            finally:
                if wrapper.poll() is None:
                    os.killpg(wrapper.pid, signal.SIGKILL)
                    wrapper.wait()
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

    def test_timeout_escalates_and_reaps_a_child_ignoring_term(self):
        (ROOT / ".work").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="gs-timeout-", dir=ROOT / ".work") as name:
            work = Path(name)
            pid_file = work / "owned-child.pid"
            child = ("import os,signal,sys,time; from pathlib import Path; "
                     "signal.signal(signal.SIGTERM,signal.SIG_IGN); "
                     "Path(sys.argv[1]).write_text(str(os.getpid())); time.sleep(90)")
            with self.assertRaisesRegex(RuntimeError, "Timed out"):
                HARNESS.bounded([sys.executable, "-c", child, str(pid_file)], cwd=work,
                                env={"PATH": "/usr/bin:/bin"}, log=work / "child.log", timeout=1)
            self.assertTrue(pid_file.exists(), "Owned child must install its TERM handler")
            with self.assertRaises(ProcessLookupError):
                os.kill(int(pid_file.read_text()), 0)

    def test_outer_deadline_allows_inner_supervisor_to_reap(self):
        (ROOT / ".work").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="gs-nested-", dir=ROOT / ".work") as name:
            work = Path(name)
            pid_file = work / "owned-child.pid"
            worker = work / "worker.py"
            worker.write_text('''import importlib.util,signal,sys
from pathlib import Path
module,work,pidfile=sys.argv[1:]
spec=importlib.util.spec_from_file_location('gs_smoke',module)
harness=importlib.util.module_from_spec(spec);spec.loader.exec_module(harness)
signal.signal(signal.SIGTERM,harness.interrupted)
child="import os,signal,sys,time; from pathlib import Path; signal.signal(signal.SIGTERM,signal.SIG_IGN); Path(sys.argv[1]).write_text(str(os.getpid())); time.sleep(90)"
harness.bounded([sys.executable,'-c',child,pidfile],cwd=Path(work),env={'PATH':'/usr/bin:/bin'},log=Path(work)/'child.log',timeout=60)
''')
            try:
                with self.assertRaisesRegex(RuntimeError, "Timed out"):
                    HARNESS.bounded([sys.executable, str(worker), str(MODULE), str(work), str(pid_file)],
                                    cwd=work, env={"PATH": "/usr/bin:/bin"}, log=work / "wrapper.log",
                                    timeout=2, grace=8)
                self.assertTrue(pid_file.exists(), "Inner supervisor must have started its child")
                with self.assertRaises(ProcessLookupError, msg="Inner child must be reaped before escalation"):
                    os.kill(int(pid_file.read_text()), 0)
            finally:
                if pid_file.exists():
                    try:
                        os.killpg(int(pid_file.read_text()), signal.SIGKILL)
                    except ProcessLookupError:
                        pass


if __name__ == "__main__":
    unittest.main()
