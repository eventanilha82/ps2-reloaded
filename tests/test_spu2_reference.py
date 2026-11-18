"""Validate lossless reference decoding and strict comparison, without a device."""
import copy
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("spu2_routing_probe", ROOT / "scripts/spu2_routing_probe.py")
PROBE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PROBE)


class Spu2ReferenceTests(unittest.TestCase):
    def stream(self):
        raw = struct.pack("<hhhhhh", -32768, 32767, -32768, 32767, -1, 0)
        return {"format": "s16le-stereo", "frames": 3,
                "runs": [[2, -32768, 32767], [1, -1, 0]],
                "sha256": hashlib.sha256(raw).hexdigest()}, raw

    def test_frozen_observations_and_inputs_are_complete(self):
        reference = json.loads((ROOT / "tests/fixtures/spu2-routing-reference.json").read_text())
        self.assertEqual(reference["input_header_sha256"], PROBE.sha(ROOT / "tests/spu2_routing_inputs.hpp"))
        self.assertFalse(reference["provenance"]["physical_console_run"])
        self.assertFalse(reference["provenance"]["DSP_model_used_to_generate_expectations"])
        self.assertEqual(reference["provenance"]["core_commit"], "fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3")
        self.assertEqual(reference["sample_rate"], 48000)
        self.assertEqual(len({case["name"] for case in reference["cases"]}), 8)
        for case in reference["cases"]:
            self.assertEqual(set(case["streams"]), {"core0", "final", "dry", "wet", "env"})
            for name, stream in case["streams"].items():
                self.assertEqual(stream["frames"], 16 if name == "env" else 512)
                self.assertEqual(len(PROBE.decode(stream)), stream["frames"] * 4)

    def test_signed_stereo_is_lossless_and_little_endian(self):
        stream, raw = self.stream()
        self.assertEqual(PROBE.decode(stream), raw)
        self.assertEqual(raw[:4], bytes([0, 128, 255, 127]))

    def test_unsigned_registers_retain_all_bits(self):
        raw = bytes([255, 255, 255, 255, 0x78, 0x56, 0x34, 0x12])
        stream = {"format": "u32le", "frames": 2, "runs": [[1, 0xffffffff], [1, 0x12345678]],
                  "sha256": hashlib.sha256(raw).hexdigest()}
        self.assertEqual(PROBE.decode(stream), raw)

    def test_invalid_or_incomplete_runs_are_refused(self):
        original, _ = self.stream()
        for fields in ({"frames": 0}, {"frames": 513}, {"frames": True},
                       {"format": "float"}, {"runs": [[0, 0, 0]]},
                       {"runs": [[True, 0, 0]]}, {"runs": [[3, 0]]},
                       {"runs": [[2, -32768, 32767]]}, {"runs": [[4, 0, 0]]}):
            stream = copy.deepcopy(original)
            stream.update(fields)
            with self.subTest(fields=fields), self.assertRaises(ValueError):
                PROBE.decode(stream)

    def test_changed_sample_cannot_reuse_the_captured_digest(self):
        stream, _ = self.stream()
        stream["runs"][1][1] ^= 1
        with self.assertRaises(ValueError):
            PROBE.decode(stream)
        stream["runs"][1][1] = 32768
        with self.assertRaises(struct.error):
            PROBE.decode(stream)

    def test_single_bit_difference_has_no_tolerance_or_alignment(self):
        _, raw = self.stream()
        equal = PROBE.compare(raw, raw, "s16le-stereo")
        self.assertEqual(equal["different_values"], 0)
        self.assertIsNone(equal["first_different_value"])
        changed = bytearray(raw)
        changed[8] ^= 1
        result = PROBE.compare(changed, raw, "s16le-stereo")
        self.assertEqual((result["values"], result["different_values"], result["first_different_value"]), (6, 1, 4))
        self.assertNotEqual(result["actual_sha256"], result["reference_sha256"])

    def test_incomplete_frames_and_unknown_formats_are_refused(self):
        for actual, expected, fmt in ((b"", b"1234", "u32le"),
                                      (b"12", b"12", "s16le-stereo"),
                                      (b"1234", b"1234", "float")):
            with self.subTest(fmt=fmt), self.assertRaises(ValueError):
                PROBE.compare(actual, expected, fmt)


if __name__ == "__main__":
    unittest.main()
