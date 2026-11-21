"""Own native process checks for launcher staging; no PS2 execution or graphics."""
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import signal
import shutil
import subprocess
import sys
import tempfile
import time
import tomllib
import unittest

from synthetic import make_elf, make_iso

ROOT = Path(__file__).resolve().parents[1]
CLI = Path(os.environ.get("PS2_RELOADED_TEST_CLI", ROOT / "target/debug/ps2-reloaded")).resolve()


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


@unittest.skipUnless(sys.platform in ("darwin", "linux") and shutil.which("cc"),
                     "Requires the installed Unix C toolchain")
class LaunchStagingTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        (ROOT / ".work/tests").mkdir(parents=True, exist_ok=True)
        scratch = tempfile.TemporaryDirectory(prefix="launch-fixture-", dir=ROOT / ".work/tests")
        cls.addClassCleanup(scratch.cleanup)
        cls.native = Path(scratch.name) / "own-launch-fixture"
        subprocess.run([shutil.which("cc"), "-std=c17", "-O2", str(ROOT / "tests/launch_fixture.c"),
                        "-o", str(cls.native)], capture_output=True, check=True, timeout=30)
        pins = tomllib.loads((ROOT / "third_party/pins.toml").read_text())["repository"]
        cls.revisions = {p["name"]: p["commit"] for p in pins}

    def setUp(self):
        scratch = tempfile.TemporaryDirectory(prefix="launch d'Ação ", dir=ROOT / ".work/tests")
        self.addCleanup(scratch.cleanup)
        self.work = Path(scratch.name)
        self.project = self.work / "project"
        (self.project / "games").mkdir(parents=True)
        manifest = (ROOT / "games/gow2.toml").read_text().replace('id = "gow2"', 'id = "launchprobe"')
        (self.project / "games/launchprobe.toml").write_text(manifest)
        self.state = self.project / ".work/ps2recomp"
        receipts = self.state / "games/launchprobe"
        receipts.mkdir(parents=True)
        self.runner = self.work / "canonical-runner"
        shutil.copy2(self.native, self.runner)
        self.elf = self.work / "own.elf"
        self.elf.write_bytes(make_elf())
        self.iso = make_iso(self.work / "own.iso")
        self.saves = self.state / "saves/launchprobe"
        self.saves.mkdir(parents=True)
        self.marker = self.saves / "persistent-save-marker"
        self.marker.write_text("preserve the player's data")
        self.originals = {p: sha(p) for p in (self.runner, self.elf, self.iso, self.marker)}
        receipt = {"format": 1, "game_id": "launchprobe", "source": str(self.iso),
                   "iso_sha256": sha(self.iso), "elf_sha256": sha(self.elf),
                   "executable_sha256": sha(self.runner),
                   "runtime_rev": self.revisions["ps2-web-recomp"],
                   "sdk_rev": self.revisions["rea-launcher-sdk"],
                   "host_os": "macos" if sys.platform == "darwin" else "linux",
                   "host_arch": {"arm64": "aarch64", "AMD64": "x86_64"}.get(platform.machine(), platform.machine()),
                   "runner": str(self.runner), "elf": str(self.elf), "save_dir": str(self.saves),
                   "build_log": str(self.work / "own-build.log"), "generated_units": 0,
                   "revision_status": "own process fixture; not game compatibility",
                   "exploration_halt": None, "scale_report_version": 1}
        self.receipt = receipts / "build.json"
        self.receipt.write_text(json.dumps(receipt))
        self.originals[self.receipt] = sha(self.receipt)
        self.command = [str(CLI), "--project", str(self.project), "run", "launchprobe",
                        "--headless", "--frames", "1", "--timeout", "8"]
        self.environment = {k: v for k, v in os.environ.items()
                            if not k.startswith(("PS2_", "SDL_", "LAUNCH_FIXTURE_"))}

    def run_cli(self, mode="normal", seconds=8):
        return subprocess.run([*self.command[:-1], str(seconds)], capture_output=True, text=True, timeout=12,
                              env={**self.environment, "LAUNCH_FIXTURE_MODE": mode,
                                   "LAUNCH_FIXTURE_STARTED": str(self.work / "started"),
                                   "LAUNCH_FIXTURE_RELEASE": str(self.work / "release")})

    def assert_originals(self):
        self.assertEqual({p: sha(p) for p in self.originals}, self.originals)

    def test_success_and_log_failure_keep_one_stage_with_fresh_files(self):
        observed = []
        logs = []
        for mode in ("normal", "normal", "bad-log", "timeout", "normal"):
            result = self.run_cli(mode, seconds=1 if mode == "timeout" else 8)
            self.assertEqual(result.returncode == 0, mode == "normal", result.stderr)
            if mode == "timeout":
                self.assertIn("Process stopped", result.stderr)
                with self.assertRaises(ProcessLookupError):
                    os.kill(int((self.work / "started").read_text()), 0)
            if mode == "bad-log":
                self.assertIn("missing code", result.stderr)
            current = set((self.state / "logs").glob("*.log")) - set(logs)
            self.assertEqual(len(current), 1)
            log = current.pop()
            logs.append(log)
            executable = Path(re.search(r"^\[launch-fixture\] executable=(.+)$", log.read_text(), re.M)[1])
            observed.append((executable, executable.stat().st_ino, sha(executable)))
            self.assert_originals()
        if sys.platform == "darwin":
            self.assertEqual(len({p for p, _, _ in observed}), 1, "One staging path per game, including failed logs")
            self.assertEqual(observed[0][0], self.state / "runs/launchprobe/current/ps2run")
            # Compare adjacent replacements; a later filesystem allocation may reuse an older inode.
            self.assertTrue(all(a[1] != b[1] for a, b in zip(observed, observed[1:])))
            self.assertEqual(len(list((self.state / "runs").rglob("ps2run"))), 1)
            for log, (_, _, digest) in zip(logs, observed):
                origin = json.loads(log.with_suffix(".origin.json").read_text())
                self.assertEqual(origin["artifact_sha256"], self.originals[self.runner])
                self.assertEqual(origin["launch_sha256"], digest)
                self.assertEqual(origin["game_id"], "launchprobe")
                self.assertEqual(origin["launch_path"], str(observed[0][0]))
                self.assertEqual(origin["inode"], observed[logs.index(log)][1])
                self.assertEqual(origin["device"], observed[0][0].stat().st_dev)
                self.assertIsNone(origin["library_bundle_identity"])
        else:
            self.assertTrue(all(p == self.runner for p, _, _ in observed))
            self.assertFalse((self.state / "runs").exists())

    def test_active_process_lock_prevents_staging_replacement(self):
        started = self.work / "started"
        release = self.work / "release"
        environment = {**self.environment, "LAUNCH_FIXTURE_MODE": "hold",
                       "LAUNCH_FIXTURE_STARTED": str(started), "LAUNCH_FIXTURE_RELEASE": str(release)}
        first = subprocess.Popen(self.command, env=environment, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                 text=True, stdin=subprocess.DEVNULL, start_new_session=True)
        try:
            deadline = time.monotonic() + 5
            while not started.exists() and first.poll() is None and time.monotonic() < deadline:
                time.sleep(0.02)
            self.assertTrue(started.exists(), "Actual fixture must start before probing its live lock")
            pid = int(started.read_text())
            os.kill(pid, 0)
            self.assertEqual(os.getpgid(pid), pid)
            executable = self.state / "runs/launchprobe/current/ps2run" if sys.platform == "darwin" else self.runner
            before = (executable.stat().st_ino, sha(executable))
            rejected = self.run_cli()
            self.assertNotEqual(rejected.returncode, 0)
            self.assertIn("the launcher is already running", rejected.stderr)
            self.assertEqual((executable.stat().st_ino, sha(executable)), before)
        finally:
            release.touch()
            try:
                _, error = first.communicate(timeout=12)
            except subprocess.TimeoutExpired:
                # Own CLI group includes preparation tools; the runtime has its own group.
                groups = [first.pid]
                if started.exists():
                    groups.append(int(started.read_text()))
                def alive(group):
                    try:
                        os.killpg(group, 0)
                        return True
                    except ProcessLookupError:
                        return False
                for requested in (signal.SIGTERM, signal.SIGKILL):
                    for group in groups:
                        try:
                            os.killpg(group, requested)
                        except ProcessLookupError:
                            pass
                    try:
                        first.communicate(timeout=3)
                    except subprocess.TimeoutExpired:
                        pass
                    deadline = time.monotonic() + 3
                    while time.monotonic() < deadline:
                        first.poll()
                        if first.returncode is not None and not any(alive(group) for group in groups):
                            break
                        time.sleep(0.02)
                    if first.returncode is not None and not any(alive(group) for group in groups):
                        break
                else:
                    self.fail(f"Owned fixture cleanup deadline: CLI={first.returncode}, "
                              f"live groups={[group for group in groups if alive(group)]}")
                raise
        self.assertEqual(first.returncode, 0, error)
        self.assert_originals()

    @unittest.skipUnless(sys.platform == "darwin", "macOS signing only")
    def test_signature_failure_preserves_the_previous_stage_and_recovers(self):
        good = self.runner.read_bytes()
        receipt_bytes = self.receipt.read_bytes()
        self.assertEqual(self.run_cli().returncode, 0)
        staged = self.state / "runs/launchprobe/current/ps2run"
        previous = (staged.stat().st_ino, sha(staged))
        # Qualified signing-negative: MH_EXECUTE with a malformed four-byte load command.
        bad = bytearray(64)
        bad[:4] = bytes.fromhex("cffaedfe")
        bad[4:8] = (0x0100000C if platform.machine() == "arm64" else 0x01000007).to_bytes(4, "little")
        bad[12:16] = (2).to_bytes(4, "little")
        bad[16:20] = (1).to_bytes(4, "little")
        bad[20:24] = (8).to_bytes(4, "little")
        bad[32:36] = (0x19).to_bytes(4, "little")
        bad[36:40] = (4).to_bytes(4, "little")
        self.runner.write_bytes(bad)
        receipt = json.loads(receipt_bytes)
        receipt["executable_sha256"] = sha(self.runner)
        self.receipt.write_text(json.dumps(receipt))
        try:
            rejected = self.run_cli()
            self.assertNotEqual(rejected.returncode, 0)
            self.assertIn("Cannot prepare local macOS launch signature", rejected.stderr)
            self.assertEqual((staged.stat().st_ino, sha(staged)), previous)
            self.assertEqual(len(list((self.state / "logs").glob("*.origin.json"))), 1)
        finally:
            self.runner.write_bytes(good)
            self.receipt.write_bytes(receipt_bytes)
        self.assertEqual(self.run_cli().returncode, 0)
        self.assertNotEqual(staged.stat().st_ino, previous[0])
        self.assertEqual(len(list((self.state / "runs").rglob("ps2run"))), 1)
        self.assert_originals()

    @unittest.skipUnless(sys.platform == "darwin", "macOS launch staging only")
    def test_staging_directory_links_are_refused_without_foreign_writes(self):
        foreign = self.work / "foreign"
        foreign.mkdir()
        sentinel = foreign / "keep"
        sentinel.write_bytes(b"own foreign-directory sentinel")
        for components in [("runs",), ("runs", "launchprobe"), ("runs", "launchprobe", "current")]:
            with self.subTest(components=components):
                alias = self.state.joinpath(*components)
                alias.parent.mkdir(parents=True, exist_ok=True)
                alias.symlink_to(foreign, target_is_directory=True)
                try:
                    rejected = self.run_cli()
                    self.assertNotEqual(rejected.returncode, 0)
                    self.assertIn("private directory", rejected.stderr)
                    self.assertEqual(list(foreign.iterdir()), [sentinel])
                    self.assertEqual(sentinel.read_bytes(), b"own foreign-directory sentinel")
                finally:
                    alias.unlink()
        self.assert_originals()
