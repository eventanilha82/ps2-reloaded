"""Player-facing CLI checks; all inputs are synthetic and remain local."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest

from synthetic import make_iso, make_elf

ROOT = Path(__file__).resolve().parents[1]
CLI = Path(os.environ.get("PS2_RELOADED_TEST_CLI", ROOT / "target/debug/ps2-reloaded")).resolve()


class CliTests(unittest.TestCase):
    def setUp(self):
        (ROOT / ".work/tests").mkdir(parents=True, exist_ok=True)
        self.scratch = tempfile.TemporaryDirectory(prefix="CLI d'Ação ", dir=ROOT / ".work/tests")
        self.work = Path(self.scratch.name)

    def tearDown(self):
        # Windows denies deleting read-only files; restore only our own fixtures
        # after all preservation assertions have completed.
        if os.name == "nt":
            for fixture in self.work.iterdir():
                if fixture.is_file():
                    fixture.chmod(0o600)
        self.scratch.cleanup()

    def run_cli(self, *args, project=ROOT):
        return subprocess.run([str(CLI), "--project", str(project), *map(str, args)], capture_output=True, text=True, encoding="utf-8", timeout=15)

    def test_help_and_bad_arguments(self):
        result = self.run_cli("--help")
        self.assertEqual(result.returncode, 0, result.stderr)
        for command in ["inspect", "build", "build-gs", "run", "verify", "compile-vu", "refresh-runtime", "doctor"]:
            self.assertIn(command, result.stdout)
        self.assertNotIn("prepare-runtime-sources", result.stdout)
        short_help = self.run_cli("-h")
        self.assertEqual(short_help.returncode, 0, short_help.stderr)
        self.assertIn("build-gs", short_help.stdout)
        long_version, short_version = self.run_cli("--version"), self.run_cli("-V")
        self.assertEqual((long_version.returncode, short_version.returncode), (0, 0))
        self.assertEqual(long_version.stdout, short_version.stdout)
        self.assertIn("ps2-reloaded", long_version.stdout)
        prepared_help = self.run_cli("prepare-runtime-sources", "--help")
        self.assertEqual(prepared_help.returncode, 0, prepared_help.stderr)
        self.assertIn("bootstrap only", prepared_help.stdout)
        self.assertEqual(self.run_cli("--unknown").returncode, 2)
        self.assertEqual(self.run_cli("run", "gow2", "--frames", "no").returncode, 2)
        self.assertEqual(self.run_cli("inspect").returncode, 2)
        self.assertEqual(self.run_cli("build-gs", "gow2").returncode, 2)
        self.assertEqual(self.run_cli("build-gs", "gow2", "own.tar.gz", "--spu2", "unknown").returncode, 2)
        for flag in ("--frames", "--rounds"):
            self.assertEqual(self.run_cli("build-gs", "gow2", "own.tar.gz", flag, "2").returncode, 2)
        native_help = self.run_cli("build-gs", "--help")
        self.assertEqual(native_help.returncode, 0, native_help.stderr)
        self.assertIn("--iso", native_help.stdout)
        self.assertIn("--dependency-archives", native_help.stdout)
        self.assertEqual(self.run_cli("build-gs", "auto", "own.tar.gz", "--dependency-archives", "own").returncode, 2)
        self.assertEqual(self.run_cli("run", "gow2", "--native-gs=true").returncode, 2)
        for action, tail in (("refresh-runtime", []), ("compile-vu", ["own-recordings"])):
            update_help = self.run_cli(action, "--help")
            self.assertEqual(update_help.returncode, 0, update_help.stderr)
            for flag in ("--native-gs", "--source-archive", "--dependency-archives"):
                self.assertIn(flag, update_help.stdout)
            for flags in (["--native-gs"], ["--source-archive", "own.tar.gz"], ["--dependency-archives", "own"]):
                self.assertEqual(self.run_cli(action, "own", *tail, *flags).returncode, 2)
        for scale in ["0", "9", "-1", "2x"]:
            self.assertEqual(self.run_cli("run", "gow2", "--scale", scale).returncode, 2)

    def test_retired_reference_probe_does_not_open_a_window(self):
        result = self.run_cli("--state-dir", self.work / "state", "probe-runtime", "gow2")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("unrecognized subcommand", result.stderr)
        self.assertFalse((self.work / "state").exists())

    def test_inspect_fingerprints_but_does_not_claim_compatibility(self):
        iso = make_iso(self.work / "My Image.ISO", boot="SCUS_974.81")
        digest = hashlib.sha256(iso.read_bytes()).hexdigest()
        iso.chmod(0o444)
        result = self.run_cli("inspect", iso)
        self.assertEqual(result.returncode, 0, result.stderr)
        inspected = json.loads(result.stdout)
        self.assertEqual(inspected["sha256"], digest)
        self.assertEqual(inspected["game_id"], "gow2")
        self.assertEqual(inspected["revision_status"], "fingerprinted-unverified")
        self.assertEqual(inspected["disc"]["elf_entry"], 0x100000)
        self.assertEqual(hashlib.sha256(iso.read_bytes()).hexdigest(), digest)
        self.assertEqual(list(self.work.iterdir()), [iso])

    def test_large_original_fixture_iso_is_sized_and_inspected_without_truncation(self):
        elf = make_elf()
        elf.extend(bytes(range(256)) * 256)
        iso = make_iso(self.work / "large-original-fixture.iso", boot="SCUS_974.81", elf=elf)
        data = iso.read_bytes()
        self.assertEqual(len(data) % 2048, 0)
        self.assertEqual(struct.unpack_from("<I", data, 16 * 2048 + 80)[0], len(data) // 2048)
        self.assertEqual(struct.unpack_from(">I", data, 16 * 2048 + 84)[0], len(data) // 2048)
        self.assertEqual(data[22 * 2048:22 * 2048 + len(elf)], elf)
        inspected = self.run_cli("inspect", iso)
        self.assertEqual(inspected.returncode, 0, inspected.stderr)
        self.assertEqual(json.loads(inspected.stdout)["disc"]["elf_sha256"], hashlib.sha256(elf).hexdigest())

    def test_unregistered_title_gets_a_generic_identity_and_reaches_build_validation(self):
        iso = make_iso(self.work / "unknown.iso")
        digest = hashlib.sha256(iso.read_bytes()).hexdigest()
        result = self.run_cli("inspect", iso)
        self.assertEqual(result.returncode, 0, result.stderr)
        inspected = json.loads(result.stdout)
        self.assertEqual(inspected["game_id"], "ps2-smok-000-00-" + hashlib.sha256(make_elf()).hexdigest()[:16])
        self.assertEqual(inspected["revision_status"], "fingerprinted-unverified")
        state = self.work / "state"
        result = self.run_cli("--state-dir", state, "build", iso, "--frames", "0")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Exploration needs positive frames", result.stderr)
        self.assertFalse(state.exists())
        self.assertEqual(hashlib.sha256(iso.read_bytes()).hexdigest(), digest)

    def test_boot_configuration_variants_keep_the_same_generic_identity(self):
        configurations = [
            b"BOOT2 = cdrom0:\\SMOK_000.00;1\r\n",
            b"  boot2 = CDROM0:/smok_000.00;1\r\n",
            b"\tBoOt2\t=\tcdrom:\\SMOK_000.00\n",
        ]
        identities = []
        for index, cnf in enumerate(configurations):
            iso = make_iso(self.work / f"boot-{index}.iso", cnf=cnf)
            before = hashlib.sha256(iso.read_bytes()).hexdigest()
            result = self.run_cli("inspect", iso)
            self.assertEqual(result.returncode, 0, result.stderr)
            inspected = json.loads(result.stdout)
            self.assertEqual(inspected["disc"]["boot_id"], "SMOK_000.00")
            identities.append((inspected["game_id"], inspected["disc"]["elf_sha256"]))
            self.assertEqual(hashlib.sha256(iso.read_bytes()).hexdigest(), before)
        self.assertEqual(identities, [identities[0]] * len(configurations))

    def test_gow1_is_recognized_without_claiming_compatibility(self):
        iso = make_iso(self.work / "gow1-fixture.iso", boot="SCUS_973.99")
        digest = hashlib.sha256(iso.read_bytes()).hexdigest()
        iso.chmod(0o444)
        result = self.run_cli("inspect", iso)
        self.assertEqual(result.returncode, 0, result.stderr)
        inspected = json.loads(result.stdout)
        self.assertEqual(inspected["game_id"], "gow1")
        self.assertEqual(inspected["revision_status"], "fingerprinted-unverified")
        self.assertEqual(inspected["sha256"], digest)
        self.assertEqual(hashlib.sha256(iso.read_bytes()).hexdigest(), digest)
        self.assertEqual(list(self.work.iterdir()), [iso])

    def test_missing_build_and_unsafe_id(self):
        state = self.work / "missing state"
        for command in ("verify", "refresh-runtime", "compile-vu"):
            tail = [self.work / "absent recordings"] if command == "compile-vu" else []
            missing = self.run_cli("--state-dir", state, command, "missing-fixture", *tail)
            self.assertNotEqual(missing.returncode, 0)
            self.assertIn("No build", missing.stderr)
            unsafe = self.run_cli("--state-dir", state, command, "../escape", *tail)
            self.assertNotEqual(unsafe.returncode, 0)
            self.assertIn("Invalid game id", unsafe.stderr)
        self.assertFalse((self.work / "absent recordings").exists())
        self.assertFalse((state / "saves").exists())
        self.assertFalse((state / "builds").exists())

    def test_native_gs_requires_its_own_receipt_and_valid_game_id(self):
        state = self.work / "private state"
        for command in [["verify", "missing-fixture", "--native-gs"],
                        ["run", "missing-fixture", "--native-gs", "--headless", "--frames", "2"]]:
            result = self.run_cli("--state-dir", state, *command)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("No registered native GS build", result.stderr)
            self.assertFalse((state / "logs").exists())
        for action, tail in (("refresh-runtime", []), ("compile-vu", [self.work / "absent recordings"])):
            flags = ["--native-gs", "--source-archive", self.work / "missing.tar.gz"]
            if os.name == "nt":
                flags += ["--dependency-archives", self.work / "absent dependencies"]
            result = self.run_cli("--state-dir", state, action, "missing-fixture", *tail, *flags)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("No registered native GS build", result.stderr)
            result = self.run_cli("--state-dir", state, action, "../escape", *tail, *flags)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("Invalid game id", result.stderr)
        self.assertFalse((state / "builds").exists())
        self.assertFalse((self.work / "absent recordings").exists())
        result = self.run_cli("--state-dir", state, "verify", "../escape", "--native-gs")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Invalid game id", result.stderr)
        result = self.run_cli("--state-dir", state, "build-gs", "missing-fixture", self.work / "missing.tar.gz")
        self.assertNotEqual(result.returncode, 0)
        self.assertTrue(any(reason in result.stderr for reason in ("No build", "no fallback selected")), result.stderr)
        self.assertFalse((state / "saves").exists())
        direct = ["--state-dir", state, "build-gs", "auto", self.work / "missing.tar.gz", "--iso", self.work / "missing.iso"]
        if os.name == "nt":
            result = self.run_cli(*direct)
            self.assertIn("Windows direct ISO builds require --dependency-archives", result.stderr)
        else:
            result = self.run_cli(*direct, "--dependency-archives", self.work / "own-deps")
            self.assertIn("applies only to native Windows", result.stderr)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse((state / "builds").exists())
        self.assertFalse((state / "saves").exists())

    def test_native_default_routes_share_the_native_receipt_without_fallback(self):
        project = self.work / "package"
        (project / "games").mkdir(parents=True)
        metadata = project / "package.json"
        metadata.write_text(json.dumps({"native_gs": {"default_backend_changed": True}}))
        state = self.work / "state"
        for action in [
            ("run", "--headless", "--frames", "1"), ("verify",),
            ("refresh-runtime",), ("compile-vu", self.work / "missing-recordings"),
        ]:
            name, *arguments = action
            args = ("--state-dir", state, name, "missing-fixture", *arguments)
            native = self.run_cli(*args, project=project)
            self.assertEqual(native.returncode, 1)
            self.assertIn("No registered native GS build", native.stderr)
            legacy = self.run_cli(*args, "--legacy-gs", project=project)
            self.assertEqual(legacy.returncode, 1)
            self.assertIn("No build for missing-fixture", legacy.stderr)
        conflict = self.run_cli("--state-dir", state, "verify", "missing-fixture",
                                "--legacy-gs", "--native-gs", project=project)
        self.assertIn("Cannot select both native and legacy GS", conflict.stderr)
        self.assertFalse((state / "builds").exists())
        self.assertFalse((state / "saves").exists())
        metadata.write_text(json.dumps({"native_gs": {"default_backend_changed": "true"}}))
        invalid = self.run_cli("--state-dir", state, "verify", "missing-fixture", project=project)
        self.assertIn("Invalid package.json", invalid.stderr)
        metadata.write_text(json.dumps({"native_gs": {"default_backend_changed": False}}))
        unchanged = self.run_cli("--state-dir", state, "verify", "missing-fixture", project=project)
        self.assertIn("No build for missing-fixture", unchanged.stderr)

    def test_malformed_iso_inputs_are_bounded_and_fail_with_a_reason(self):
        iso = make_iso(self.work / "broken.iso")
        good = iso.read_bytes()
        corruptions = [b"short", good[:20000], good[:16 * 2048] + bytes(2048) + good[17 * 2048:]]
        cyclic = bytearray(good)
        # Add a recursive directory entry instead of SYSTEM.CNF.
        cyclic[20 * 2048 + 68 + 25] = 2
        struct.pack_into("<I", cyclic, 20 * 2048 + 68 + 2, 20)
        struct.pack_into("<I", cyclic, 20 * 2048 + 68 + 10, 2048)
        corruptions.append(cyclic)
        invalid_elf = bytearray(good)
        invalid_elf[22 * 2048:22 * 2048 + 4] = b"NOPE"
        corruptions.append(invalid_elf)
        for data in corruptions:
            iso.write_bytes(data)
            result = self.run_cli("inspect", iso)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("Cannot inspect ISO", result.stderr)
            self.assertNotIn("Traceback", result.stderr)


if __name__ == "__main__":
    unittest.main()
