"""Bootstrap dispatch contracts; external builders/fetchers are fake boundaries."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class BootstrapTests(unittest.TestCase):
    def setUp(self):
        (ROOT / ".work/tests").mkdir(parents=True, exist_ok=True)
        self.temp = tempfile.TemporaryDirectory(prefix="Bootstrap d'Ação ", dir=ROOT / ".work/tests")
        self.work = Path(self.temp.name)
        for name in ["scripts", "bin", "fake-bin", ".tools/python/bin", "home", "tmp"]:
            (self.work / name).mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / "scripts/bootstrap.sh", self.work / "scripts/bootstrap.sh")
        self.log = self.work / "dispatch.log"
        self.env = {"PATH": str(self.work / "fake-bin") + ":/usr/bin:/bin", "HOME": str(self.work / "home"),
                    "TMPDIR": str(self.work / "tmp"), "PS2_BOOTSTRAP_TEST_LOG": str(self.log)}
        self.executable("fake-bin/uname", '#!/bin/sh\ncase "$1" in -s) echo Darwin;; -m) echo arm64;; *) exit 91;; esac\n')
        for name in ["fake-bin/python3", ".tools/python/bin/cmake", ".tools/python/bin/ninja"]:
            self.executable(name, '#!/bin/sh\nprintf "%s\\n" "boundary:$*" >> "$PS2_BOOTSTRAP_TEST_LOG"\n')
        for name in ["fake-bin/cargo", "scripts/cargo.sh"]:
            self.executable(name, '#!/bin/sh\nprintf "CARGO_CALLED\\n" >> "$PS2_BOOTSTRAP_TEST_LOG"\nexit 95\n')
        self.cli = self.work / "bin/ps2-reloaded"
        self.executable("bin/ps2-reloaded", '#!/bin/sh\nprintf "%s\\n" "prebuilt:$*" >> "$PS2_BOOTSTRAP_TEST_LOG"\nexit "${PS2_BOOTSTRAP_TEST_PREP_EXIT:-0}"\n')

    def executable(self, name, body):
        target = self.work / name
        target.write_text(body)
        target.chmod(0o755)

    def tearDown(self):
        self.temp.cleanup()

    def run_bootstrap(self):
        return subprocess.run(["/bin/bash", str(self.work / "scripts/bootstrap.sh"), "--dependencies-only"],
                              cwd=self.work, env=self.env, capture_output=True, text=True, timeout=15)

    def test_package_prepares_sources_with_prebuilt_cli_without_cargo(self):
        before = (hashlib.sha256(self.cli.read_bytes()).hexdigest(), self.cli.stat().st_mtime_ns)
        result = self.run_bootstrap()
        self.assertEqual(result.returncode, 0, result.stderr)
        calls = self.log.read_text()
        self.assertNotIn("CARGO_CALLED", calls)
        self.assertIn(f"prebuilt:--project {self.work} prepare-runtime-sources", calls)
        self.assertEqual((hashlib.sha256(self.cli.read_bytes()).hexdigest(), self.cli.stat().st_mtime_ns), before)
        self.assertIn("packaged CLI was preserved", result.stdout)

    def test_failed_source_preparation_cannot_report_ready(self):
        self.env["PS2_BOOTSTRAP_TEST_PREP_EXIT"] = "17"
        result = self.run_bootstrap()
        self.assertEqual(result.returncode, 17)
        self.assertNotIn("dependencies are ready", result.stdout)
        self.assertNotIn("CARGO_CALLED", self.log.read_text())

    def test_missing_prebuilt_cli_stops_before_dependency_work(self):
        self.cli.unlink()
        result = self.run_bootstrap()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("prebuilt CLI", result.stderr)
        self.assertFalse(self.log.exists())


if __name__ == "__main__":
    unittest.main()
