"""Pin independently captured mode evidence and reject unusable native samples."""
import hashlib
import json
from pathlib import Path
import unittest

from video_timing_fixture import fixture, read_result

ROOT = Path(__file__).resolve().parents[1]


class VideoTimingTests(unittest.TestCase):
    def test_independent_mode_identity_and_steady_state_samples(self):
        reference = json.loads((ROOT / "tests/fixtures/video-timing-reference.json").read_text())
        self.assertFalse(reference["provenance"]["physical_console_run"])
        previous = None
        for case in reference["cases"]:
            elf, layout = fixture(case["mode"])
            self.assertEqual(hashlib.sha256(elf).hexdigest(), case["elf_sha256"])
            self.assertEqual(layout, case["layout"])
            first, last = case["samples"]
            self.assertEqual(last["cycles"] - first["cycles"],
                             (last["frames"] - first["frames"]) * case["ee_cycles_per_vblank"])
            if previous is not None:
                self.assertEqual(elf[:0x2100] + elf[0x2114:], previous[:0x2100] + previous[0x2114:])
            previous = elf
        self.assertEqual(len(reference["cases"]), 6)

    def test_complete_stop_and_mailbox_are_required(self):
        _, layout = fixture()
        log = ("[ee] stopped after 120 frames, 590807279 cycles: frame limit reached\n"
               "[peek] 00102000: 00000001 00000001 00000002 00000000\n"
               "[peek] 00102010: 43525431 00000000 00000000 00000000\n")
        self.assertEqual(read_result(log, layout, 120)["cycles"], 590807279)
        for invalid in (log.replace("frame limit reached", "Exit"),
                        log.replace("after 120 frames", "after 121 frames"),
                        log.replace("43525431", "00000000"),
                        log.split("[peek] 00102010:")[0],
                        log + "HOST_ERROR: invalid call\n", log + log):
            with self.assertRaises(ValueError):
                read_result(invalid, layout, 120)


if __name__ == "__main__":
    unittest.main()
