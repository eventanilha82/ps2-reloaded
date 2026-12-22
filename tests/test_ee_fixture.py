"""Guard the independent fixture identity and reject incomplete native evidence."""
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

from ee_fixture import fixture, read_mailbox
from cpcond_fixture import fixture as cpcond_fixture
from osd_config_fixture import fixture as osd_config_fixture
from fpu_control_fixture import fixture as fpu_control_fixture
from fpu_flags_fixture import fixture as fpu_flags_fixture
from fpu_status_fixture import fixture as fpu_status_fixture
from fpu_div_fixture import fixture as fpu_div_fixture
from fpu_sqrt_fixture import fixture as fpu_sqrt_fixture
from fpu_minmax_fixture import fixture as fpu_minmax_fixture, expected_mailbox as minmax_expected_mailbox
from fpu_mul_fixture import fixture as fpu_mul_fixture, expected_mailbox as mul_expected_mailbox
from fpu_accumulator_fixture import fixture as accumulator_fixture, expected_mailbox as accumulator_expected_mailbox
from ee_accumulator_snapshot import fixture as accumulator_snapshot_fixture
from fpu_rsqrt_flags_fixture import fixture as fpu_rsqrt_flags_fixture
from fpu_rsqrt_fixture import fixture as fpu_rsqrt_fixture
from fpu_divunit_fixture import fixture as fpu_divunit_fixture, expected_mailbox as divunit_expected_mailbox
from dma_chcr_fixture import fixture as dma_chcr_fixture
from ipu_fifo_fixture import command_data_fixture as ipu_command_data_fixture
from vif_fixture import fixture as vif_fixture, expected_mailbox as vif_expected_mailbox
from vif_partial_fixture import fixture as vif_partial_fixture, expected_mailbox as vif_partial_expected_mailbox
from vif_stream_fixture import fixture as vif_stream_fixture, expected_mailbox as vif_stream_expected_mailbox
from vif_formats_fixture import fixture as vif_formats_fixture, expected_mailbox as vif_formats_expected_mailbox
from vif_pointer_fixture import encode_mailbox as vif_pointer_mailbox, fixture as vif_pointer_fixture
from vif_irq_fixture import fixture as vif_irq_fixture, expected_mailbox as vif_irq_expected_mailbox
from vif_tag_fixture import fixture as vif_tag_fixture
from vif_tag_fixture import packed_fixture as vif_tag_packed_fixture, TAGS as VIF_TAGS
from vu_clip_fixture import fixture as vu_clip_fixture, expected_mailbox as vu_clip_expected_mailbox

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("capture_ee_reference", ROOT / "scripts/capture_ee_reference.py")
CAPTURE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CAPTURE)


class PinePeer:
    """Wire boundary with fragmented replies; no emulator or real socket."""
    def __init__(self, reply):
        self.reply = bytearray(reply)
        self.sent = b""

    def sendall(self, data):
        self.sent = data

    def recv(self, count):
        part = bytes(self.reply[:min(count, 2)])
        del self.reply[:len(part)]
        return part


class EeReferenceTests(unittest.TestCase):
    def setUp(self):
        self.elf, self.layout = fixture()
        self.frozen = json.loads((ROOT / "tests/fixtures/ee-reference.json").read_text())
        self.raw = struct.pack(f"<{len(self.frozen['mailbox_words'])}I",
                               *(int(w, 16) for w in self.frozen["mailbox_words"]))
        self.log = "[ee] stopped after 2 frames, 11796484 cycles: frame limit reached\n"
        for i in range(0, len(self.raw), 16):
            words = struct.unpack_from("<4I", self.raw, i)
            self.log += f"[peek] {self.layout['mailbox'] + i:08X}:" + "".join(f" {w:08X}" for w in words) + "\n"

    def test_reference_identity_and_complete_mailbox(self):
        self.assertEqual(hashlib.sha256(self.elf).hexdigest(), self.frozen["elf_sha256"])
        self.assertEqual(self.layout, self.frozen["layout"])
        self.assertEqual(hashlib.sha256(self.raw).hexdigest(), self.frozen["mailbox_sha256"])
        self.assertEqual(read_mailbox(self.log, self.layout, 2), self.raw)

    def test_cpcond_published_values_and_branch_contract_identity(self):
        elf, layout = cpcond_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/cpcond-reference.json").read_text())
        raw = struct.pack(f"<{len(frozen['mailbox_words'])}I",
                          *(int(w, 16) for w in frozen["mailbox_words"]))
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256((ROOT / "tests/cpcond_fixture.py").read_bytes()).hexdigest(),
                         frozen["fixture_generator_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), layout["bytes"])
        self.assertEqual(raw[-64:], b"\xA5" * 64)
        values = [struct.unpack_from("<I", raw, c["offset"])[0] for c in layout["cases"]]
        self.assertEqual(values[:6], frozen["provenance"]["published_values"])
        self.assertEqual(values[6:], [5, 3, 5, 2, 3, 5, 2, 5])
        self.assertFalse(frozen["provenance"]["physical_execution_of_our_fixture"])

    def test_osd_probe_identity_matches_independently_executed_ELF(self):
        elf, layout = osd_config_fixture()
        frozen = json.loads((ROOT / "docs/evidence/osd-calendar.json").read_text())["own_fixture"]
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["ELF_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(hashlib.sha256((ROOT / frozen["generator"]).read_bytes()).hexdigest(),
                         frozen["generator_sha256"])
        self.assertTrue(frozen["undefined_V0_not_compared"])
        self.assertFalse(frozen["physical_console_run"])

    def test_fpu_control_fixture_and_published_reference_identity(self):
        elf, layout = fpu_control_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-control-reference.json").read_text())
        raw = struct.pack(f"<{len(frozen['mailbox_words'])}I",
                          *(int(w, 16) for w in frozen["mailbox_words"]))
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(len(raw), layout["bytes"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(frozen["provenance"]["kind"], "published-PS2-hardware-observations")
        self.assertEqual(hashlib.sha256((ROOT / frozen["provenance"]["notice"]).read_bytes()).hexdigest(),
                         "46d9b612667d324da59b8a7bb0adf3be40f6a3eff68ade1b246d667181564edf")

    def test_div_fixture_identity_and_separate_expectations(self):
        elf, layout = fpu_div_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-div-reference.json").read_text())
        raw = struct.pack(f"<{len(frozen['mailbox_words'])}I",
                          *(int(w, 16) for w in frozen["mailbox_words"]))
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(len(raw), layout["bytes"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])

    def test_sqrt_fixture_identity_and_separate_expectations(self):
        elf, layout = fpu_sqrt_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-sqrt-reference.json").read_text())
        raw = struct.pack(f"<{len(frozen['mailbox_words'])}I",
                          *(int(w, 16) for w in frozen["mailbox_words"]))
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(len(raw), layout["bytes"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])

    def test_rsqrt_flags_fixture_identity_and_explicit_scope(self):
        elf, layout = fpu_rsqrt_flags_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-rsqrt-flags-reference.json").read_text())
        raw = struct.pack(f"<{len(frozen['mailbox_words'])}I",
                          *(int(w, 16) for w in frozen["mailbox_words"]))
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(len(raw), layout["bytes"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        for case in layout["cases"]:
            at = case["offset"]
            self.assertEqual(raw[at:at + 8] + raw[at + 12:at + 16], b"\xA5" * 12)
        self.assertFalse(frozen["provenance"]["physical_console_run"])

    def test_vif_hardware_oracle_identity_and_projection(self):
        elf, layout = vif_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-reference.json").read_text())
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        self.assertEqual(frozen["layout_serialization"]["separators"], [",", ":"])
        raw = vif_expected_mailbox(frozen, layout)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), 164224)
        self.assertEqual(len(layout["cases"]), 570)
        self.assertFalse(frozen["provenance"]["physical_execution_of_our_fixture"])
        self.assertEqual(hashlib.sha256((ROOT / "tests/vif_fixture.py").read_bytes()).hexdigest(),
                         frozen["fixture_generator_sha256"])
        self.assertEqual(hashlib.sha256((ROOT / "tests/dma_fixture.py").read_bytes()).hexdigest(),
                         frozen["transport_generator_sha256"])
        for case in layout["cases"]:
            at = case["offset"] + case["bytes_written"]
            self.assertEqual(raw[at:case["offset"] + 288], b"\xA5" * (288 - case["bytes_written"]))

    def test_vif_partial_original_core_identity_and_canaries(self):
        elf, layout = vif_partial_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-partial-reference.json").read_text())
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        raw = vif_partial_expected_mailbox(frozen, layout)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), frozen["mailbox_bytes"])
        self.assertEqual(len(layout["cases"]), 80)
        self.assertEqual(frozen["provenance"]["kind"], "unmodified-reference-core-run")
        self.assertTrue(frozen["provenance"]["EE_modes_equal"])
        self.assertFalse(frozen["provenance"]["physical_console_run"])
        self.assertFalse(frozen["provenance"]["numeric_model_used_for_expectations"])
        for name, key in [("vif_partial_fixture.py", "fixture_generator_sha256"),
                          ("dma_fixture.py", "transport_generator_sha256")]:
            self.assertEqual(hashlib.sha256((ROOT / "tests" / name).read_bytes()).hexdigest(), frozen[key])
        for case in layout["cases"]:
            end = case["offset"] + case["bytes_written"]
            self.assertEqual(raw[end:case["offset"] + 288], bytes([0xA5]) * (288 - case["bytes_written"]))

    def test_vif_stream_independent_identity_and_canaries(self):
        elf, layout = vif_stream_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-stream-reference.json").read_text())
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        raw = vif_stream_expected_mailbox(frozen, layout)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), 46144)
        self.assertEqual(len(layout["cases"]), 160)
        self.assertTrue(frozen["provenance"]["EE_modes_equal"])
        self.assertFalse(frozen["provenance"]["physical_console_run"])
        self.assertFalse(frozen["provenance"]["numeric_model_used_for_expectations"])
        for name, key in [("vif_stream_fixture.py", "fixture_generator_sha256"),
                          ("dma_fixture.py", "transport_generator_sha256")]:
            self.assertEqual(hashlib.sha256((ROOT / "tests" / name).read_bytes()).hexdigest(), frozen[key])
        for case in layout["cases"]:
            end = case["offset"] + case["bytes_written"]
            self.assertEqual(raw[end:case["offset"] + 288], b"\xA5" * (288 - case["bytes_written"]))

    def test_vif_stream_observes_both_sides_of_the_same_command(self):
        elf, layout = vif_stream_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-stream-reference.json").read_text())
        raw = vif_stream_expected_mailbox(frozen, layout)
        for index, case in enumerate(layout["cases"]):
            selector = struct.unpack_from("<I", elf, 0x100 + 0x104000 - layout["entry"] + index * 64 + 52)[0]
            self.assertEqual(selector, 1 if case["stage"] == "begin" else 0)
            values = struct.unpack_from("<24I", raw, case["offset"])
            if case["stage"] == "begin" and case["prefix"] < 4:
                self.assertEqual(values[2], 4 - case["prefix"])
                self.assertEqual(values[4:8], (0x1000, 0x2000, 0x3000, 0x4000))
                self.assertEqual(values[8:], (0xDEADC0DE,) * 16)
            else:
                self.assertEqual(values[2:4], (0, 0))
                self.assertNotEqual(values[8:], (0xDEADC0DE,) * 16)

    def test_vif_stream_refuses_mixed_or_incomplete_oracles(self):
        _, layout = vif_stream_fixture()
        for damage in ("count", "name", "length", "empty"):
            frozen = json.loads((ROOT / "tests/fixtures/vif-stream-reference.json").read_text())
            if damage == "count": frozen["observations"].pop()
            elif damage == "name": frozen["observations"][0][0] = "different-observation"
            elif damage == "length": frozen["observations"][0].pop()
            else: frozen["observations"][0] = []
            with self.subTest(damage=damage), self.assertRaises(ValueError):
                vif_stream_expected_mailbox(frozen, layout)
        frozen = json.loads((ROOT / "tests/fixtures/vif-stream-reference.json").read_text())
        elf, history = vif_stream_fixture(True)
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["diagnostic_history_elf_sha256"])
        with self.assertRaises(ValueError):
            vif_stream_expected_mailbox(frozen, history)

    def test_vif_tag_reference_identity_and_tail_guard(self):
        elf, layout = vif_tag_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-tag-reference.json").read_text())
        words = [int(word, 16) for word in frozen["mailbox_words"]]
        raw = struct.pack(f"<{len(words)}I", *words)
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), 704)
        self.assertEqual(raw[-64:], b"\xA5" * 64)
        self.assertEqual(len(layout["cases"]), 12)

    def test_vif_packed_tag_partitions_carry_identical_words(self):
        elf, layout = vif_tag_packed_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-tag-packed-reference.json").read_text())
        words = [int(word, 16) for word in frozen["mailbox_words"]]
        raw = struct.pack(f"<{len(words)}I", *words)
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), 2816)
        self.assertEqual(raw[-64:], b"\xA5" * 64)
        tags_start = 0x100 + VIF_TAGS - layout["entry"]
        self.assertEqual(len(layout["cases"]), 24)
        for index in range(0, len(layout["cases"]), 2):
            contiguous = struct.unpack_from("<12I", elf, tags_start + index * 0x40)
            split = struct.unpack_from("<12I", elf, tags_start + (index + 1) * 0x40)
            self.assertEqual((contiguous[0], contiguous[4]), (0x10000000, 0x70000001))
            self.assertEqual((split[0], split[8]), (0x10000001, 0x70000000))
            self.assertEqual(contiguous[2:4] + contiguous[6:12], split[2:8] + split[10:12])

    def test_dma_chcr_reference_identity_and_guards(self):
        elf, layout = dma_chcr_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/dma-chcr-reference.json").read_text())
        words = [int(word, 16) for word in frozen["mailbox_words"]]
        raw = struct.pack(f"<{len(words)}I", *words)
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), layout["bytes"])
        self.assertEqual(len(layout["cases"]), 14)
        for case in layout["cases"]:
            end = case["offset"] + case["bytes_written"]
            self.assertEqual(raw[end:end + 16], b"\xA5" * 16, case["name"])

    def test_ipu_command_data_reference_identity_and_64_bit_loads(self):
        elf, layout = ipu_command_data_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/ipu-command-data-reference.json").read_text())
        words = [int(word, 16) for word in frozen["mailbox_words"]]
        raw = struct.pack(f"<{len(words)}I", *words)
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), layout["bytes"])
        code = struct.unpack_from(f"<{layout['words']}I", elf, 0x100)
        self.assertEqual(sum(word >> 26 == 0x37 for word in code), 3)
        self.assertEqual(sum(word >> 26 == 0x3F for word in code), 3)

    def test_vif_formats_original_core_identity_and_tail_guard(self):
        elf, layout = vif_formats_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-formats-reference.json").read_text())
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        raw = vif_formats_expected_mailbox(frozen, layout)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), 46208)
        self.assertEqual(raw[-64:], b"\xA5" * 64)
        self.assertEqual(len(layout["cases"]), 160)
        self.assertEqual(len({case["format"] for case in layout["cases"]}), 21)
        self.assertTrue(frozen["provenance"]["EE_modes_equal"])
        self.assertTrue(frozen["provenance"]["same_VIF_engine_in_both_EE_modes"])
        self.assertFalse(frozen["provenance"]["physical_console_run"])
        self.assertFalse(frozen["provenance"]["numeric_model_used_for_expectations"])
        for name, key in [("vif_formats_fixture.py", "fixture_generator_sha256"),
                          ("dma_fixture.py", "transport_generator_sha256"),
                          ("vif_fixture.py", "input_format_table_sha256")]:
            self.assertEqual(hashlib.sha256((ROOT / "tests" / name).read_bytes()).hexdigest(), frozen[key])

    def test_vif_pointer_preserves_raw_reference_and_documented_widths(self):
        elf, layout = vif_pointer_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-pointer-reference.json").read_text())
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        reference = frozen["reference_observations"]
        expected = frozen["observations"]
        for observations, key in [(reference, "reference_mailbox_sha256"), (expected, "mailbox_sha256")]:
            raw = vif_pointer_mailbox(observations, layout)
            self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen[key])
            self.assertEqual(raw[-16:], b"\xA5" * 16)
        differences = {(name, field): (value, expected[name][field])
                       for name, row in reference.items() for field, value in row.items()
                       if expected[name][field] != value}
        self.assertEqual(differences, {
            ("vif0-overflow-call", "ITOPS"): (0xA5, 0x3A5),
            ("vif0-overflow-call", "ITOP"): (0xA5, 0x3A5),
            ("vif0-overflow-continue", "ITOPS"): (0xFE, 0x2FE),
            ("vif0-overflow-continue", "ITOP"): (0xFE, 0x2FE),
        })
        self.assertEqual(expected["vif1-before-wrap-latch"]["TOPS"], 0x400)
        self.assertEqual(expected["vif1-wrap-continue"]["TOP"], 0x3FE)

    def test_vif_formats_batches_preserve_transport_and_separate_oracles(self):
        elf, first = vif_formats_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-formats-reference.json").read_text())
        instructions = elf[0x100:0x100 + first["words"] * 4]
        seen, padding = set(), 0
        for batch in range(first["batches"]):
            image, layout = vif_formats_fixture(batch)
            self.assertEqual(image[:0x100], elf[:0x100])
            self.assertEqual(image[0x100:0x100 + first["words"] * 4], instructions)
            self.assertEqual(len(image), len(elf))
            self.assertEqual(image[-64:], b"\xA5" * 64)
            for index, case in enumerate(layout["cases"]):
                selector = struct.unpack_from("<I", image, 0x100 + 0x104000 - layout["entry"] + index * 64 + 52)[0]
                self.assertEqual(selector, 1 if case["stage"] == "begin" else 0)
                self.assertEqual(case["bytes_written"], 288)
                if case["stage"] == "begin":
                    if case.get("padding"):
                        padding += 1
                    else:
                        self.assertNotIn(case["name"], seen)
                        seen.add(case["name"])
            if batch:
                with self.assertRaises(ValueError):
                    vif_formats_expected_mailbox(frozen, layout)
        self.assertEqual(len(seen), 3984)
        self.assertEqual(padding, 16)
        for batch in (-1, first["batches"]):
            with self.assertRaises(ValueError):
                vif_formats_fixture(batch)

    def test_vif_irq_console_observations_keep_complete_stat_and_guards(self):
        elf, layout = vif_irq_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vif-irq-reference.json").read_text())
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        raw = vif_irq_expected_mailbox(frozen, layout)
        self.assertEqual(len(raw), 1792)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(frozen["provenance"]["kind"], "published-PS2-VIF-observations")
        self.assertFalse(frozen["provenance"]["physical_execution_of_our_fixture"])
        self.assertEqual(len(layout["cases"]), 6)
        self.assertEqual(layout["words"], 88)
        for name, key in [("vif_irq_fixture.py", "fixture_generator_sha256"),
                          ("dma_fixture.py", "transport_generator_sha256")]:
            self.assertEqual(hashlib.sha256((ROOT / "tests" / name).read_bytes()).hexdigest(), frozen[key])
        for index, case in enumerate(layout["cases"]):
            end = case["offset"] + case["bytes_written"]
            self.assertEqual(raw[end:case["offset"] + 288], b"\xA5" * (288 - case["bytes_written"]))
            read_base = struct.unpack_from("<I", elf, 0x100 + 0x104000 - layout["entry"] + index * 64 + 44)[0]
            masks = [struct.unpack_from("<I", elf, 0x100 + read_base - layout["entry"] + j * 8 + 4)[0]
                     for j in range(2)]
            self.assertEqual(masks, [0xFFFFFFFF, 0xFFFFFFFF])

    def test_vif_irq_rejects_mixed_or_incomplete_observations(self):
        _, layout = vif_irq_fixture()
        for damage in ("count", "name", "length", "empty"):
            frozen = json.loads((ROOT / "tests/fixtures/vif-irq-reference.json").read_text())
            if damage == "count": frozen["observations"].pop()
            elif damage == "name": frozen["observations"][0][0] = "different-observation"
            elif damage == "length": frozen["observations"][0].pop()
            else: frozen["observations"][0] = []
            with self.subTest(damage=damage), self.assertRaises(ValueError):
                vif_irq_expected_mailbox(frozen, layout)

    def test_vu_clip_frozen_inputs_observations_and_guards(self):
        elf, layout = vu_clip_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/vu-clip-reference.json").read_text())
        programs = json.loads((ROOT / "tests/fixtures/vu-clip-programs.json").read_text())["programs"]
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        raw = vu_clip_expected_mailbox(frozen, layout)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), 9280)
        self.assertEqual(len(programs), 16)
        self.assertEqual(sum(len(r["words"]) for r in frozen["observations"]), 28)
        self.assertFalse(frozen["provenance"]["physical_execution_of_our_fixture"])
        self.assertFalse(frozen["provenance"]["numeric_model_used_for_expectations"])
        for name, digest in frozen["source_sha256"].items():
            self.assertEqual(hashlib.sha256((ROOT / name).read_bytes()).hexdigest(), digest)
        for index, (program, observation) in enumerate(zip(programs, frozen["observations"])):
            self.assertEqual(program["observed_vi"], observation["observed_vi"])
            self.assertEqual(len(program["observed_vi"]), len(observation["words"]))
            # FCGET exposes 12 bits, not all 24 CLIP history bits.
            self.assertTrue(all(int(word, 16) < 4096 for word in observation["words"]))
            a, b = layout["cases"][index], layout["cases"][index + 16]
            self.assertEqual(a["reference_kind"], "published-vu0")
            self.assertEqual(b["reference_kind"], "same-ISA-unit1-projection")
            self.assertEqual(raw[a["offset"]:a["offset"] + a["bytes_written"]],
                             raw[b["offset"]:b["offset"] + b["bytes_written"]])
        for case in layout["cases"]:
            at = case["offset"] + case["bytes_written"]
            self.assertEqual(raw[at:case["offset"] + 288], b"\xA5" * (288 - case["bytes_written"]))

    def test_published_fpu_exception_flags_have_complete_frozen_identity(self):
        elf, layout = fpu_flags_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-flags-reference.json").read_text())
        observed = ROOT / "tests/fixtures/fpu-flags-observations.json"
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256((ROOT / "tests/fpu_flags_fixture.py").read_bytes()).hexdigest(),
                         frozen["fixture_generator_sha256"])
        self.assertEqual(hashlib.sha256(observed.read_bytes()).hexdigest(), frozen["observations_sha256"])
        self.assertEqual(layout, frozen["layout"])
        raw = struct.pack(f"<{len(frozen['mailbox_words'])}I",
                          *(int(w, 16) for w in frozen["mailbox_words"]))
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), layout["bytes"])
        self.assertEqual(len(layout["cases"]), 7)
        for case, row in zip(layout["cases"], json.loads(observed.read_text())["observations"]):
            self.assertEqual(struct.unpack_from("<QQ", raw, case["offset"]),
                             (0x01000001, row["expected_FCR31"]))
        self.assertFalse(frozen["provenance"]["numeric_model_used_for_expectations"])
        self.assertFalse(frozen["provenance"]["physical_execution_of_own_fixture"])

    def test_own_status_alias_and_transition_contract_identity(self):
        elf, layout = fpu_status_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-status-reference.json").read_text())
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256((ROOT / "tests/fpu_status_fixture.py").read_bytes()).hexdigest(),
                         frozen["fixture_generator_sha256"])
        self.assertEqual(layout, frozen["layout"])
        raw = struct.pack(f"<{len(frozen['mailbox_words'])}I",
                          *(int(w, 16) for w in frozen["mailbox_words"]))
        self.assertEqual(len(layout["cases"]), 19)
        self.assertEqual(len(raw), layout["bytes"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        for case in layout["cases"]:
            self.assertEqual(raw[case["offset"] + 28:case["offset"] + 32], b"\xA5" * 4)
        self.assertEqual(raw[-64:], b"\xA5" * 64)
        self.assertEqual({(c["function"], c["fd"]) for c in layout["cases"][:12]},
                         {(fn, fd) for fn in (5, 7, 40, 41) for fd in (1, 2, 3)})
        self.assertFalse(frozen["provenance"]["physical_execution_of_own_fixture"])
        self.assertFalse(frozen["provenance"]["candidate_helpers_or_outputs_used_for_expectations"])

    def test_accumulator_status_contract_rejects_resealed_missing_unknown_and_duplicate_contexts(self):
        _, layout = accumulator_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-accumulator-reference.json").read_text())
        original = json.loads((ROOT / "tests/fixtures/fpu-accumulator-status.json").read_text())
        missing = json.loads(json.dumps(original))
        missing["statuses"].pop(next(iter(missing["statuses"])))
        unknown = json.loads(json.dumps(original))
        unknown["statuses"]["unknown-context"] = "01000001"
        wrong_word = json.loads(json.dumps(original))
        wrong_word["statuses"][next(iter(wrong_word["statuses"]))] = "100000000"
        wrong_fixture = json.loads(json.dumps(original))
        wrong_fixture["fixture_elf_sha256"] = "0" * 64
        blobs = [json.dumps(v).encode() for v in (missing, unknown, wrong_word, wrong_fixture)]
        name, value = next(iter(original["statuses"].items()))
        duplicate = json.dumps(original).replace('"statuses": {',
                    '"statuses": {' + json.dumps(name) + ': ' + json.dumps(value) + ', ', 1).encode()
        blobs.append(duplicate)
        with tempfile.TemporaryDirectory(prefix="ps2-fcr-contract-") as directory:
            candidate = Path(directory) / "status.json"
            for blob in blobs:
                candidate.write_bytes(blob)
                resealed = {**frozen, "status_contract_sha256": hashlib.sha256(blob).hexdigest()}
                with patch("fpu_accumulator_fixture.STATUS_CONTRACT", candidate):
                    with self.assertRaises(ValueError):
                        accumulator_expected_mailbox(resealed, layout)

    def test_accumulator_published_values_histories_and_snapshot_identity(self):
        elf, layout = accumulator_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-accumulator-reference.json").read_text())
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256((ROOT / "tests/fpu_accumulator_fixture.py").read_bytes()).hexdigest(),
                         frozen["fixture_generator_sha256"])
        self.assertEqual(hashlib.sha256(json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()).hexdigest(),
                         frozen["layout_canonical_sha256"])
        raw = accumulator_expected_mailbox(frozen, layout)
        self.assertEqual(len(raw), 13888)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(layout["cases"]), 430)
        history = [c for c in layout["cases"] if c["kind"] == "history"]
        self.assertEqual(len(history), 42)
        self.assertEqual({c["seed"] for c in history}, {0, 0x0083C078})
        for seed in (0, 0x0083C078):
            a, b = [c for c in history if c["seed"] == seed][:2]
            self.assertEqual(struct.unpack_from("<2I", raw, a["offset"]), (0, 0x7FFFFFFF))
            self.assertEqual(struct.unpack_from("<2I", raw, b["offset"]), (0x7FFFFFFF, 0x7FFFFFFF))
        for case in layout["cases"]:
            self.assertEqual(raw[case["offset"] + 24:case["offset"] + 32], b"\xA5" * 8)
        self.assertEqual(raw[-64:], b"\xA5" * 64)
        self.assertFalse(frozen["provenance"]["physical_execution_of_our_fixture"])
        self.assertFalse(frozen["provenance"]["numeric_columns_from_model"])
        self.assertTrue(frozen["provenance"]["status_columns_from_model"])
        with self.assertRaises(ValueError):
            accumulator_expected_mailbox({**frozen, "observations_sha256": "0" * 64}, layout)
        state_elf, state_layout = accumulator_snapshot_fixture()
        state = frozen["snapshot_fixture"]
        self.assertEqual(hashlib.sha256(state_elf).hexdigest(), state["elf_sha256"])
        self.assertEqual(hashlib.sha256((ROOT / "tests/ee_accumulator_snapshot.py").read_bytes()).hexdigest(),
                         state["generator_sha256"])
        self.assertEqual(state_layout, state["layout"])

    def test_mul_published_numeric_transport_identity(self):
        elf, layout = fpu_mul_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-mul-reference.json").read_text())
        observed = json.loads((ROOT / "tests/fixtures/fpu-mul-observations.json").read_text())
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256((ROOT / "tests/fpu_mul_fixture.py").read_bytes()).hexdigest(),
                         frozen["fixture_generator_sha256"])
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        raw = mul_expected_mailbox(frozen, layout)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), 4864)
        self.assertEqual(len(observed["observations"]), 72)
        self.assertEqual(len(layout["cases"]), 148)
        self.assertEqual({c["fd"] for c in layout["cases"] if c["op"] == "mul"}, {1, 2, 3})
        self.assertEqual({c["fd"] for c in layout["cases"] if c["op"] == "mula"}, {0})
        self.assertFalse(frozen["provenance"]["physical_execution_of_our_fixture"])
        self.assertFalse(frozen["provenance"]["FCR31_or_hidden_ACC_overflow_claim"])
        self.assertFalse(observed["provenance"]["numeric_model_used_for_expectations"])
        for case in layout["cases"]:
            self.assertEqual(raw[case["offset"] + 20:case["offset"] + 32], b"\xA5" * 12)
        self.assertEqual(raw[-64:], b"\xA5" * 64)
        with self.assertRaises(ValueError):
            mul_expected_mailbox({**frozen, "observations_sha256": "0" * 64}, layout)

    def test_minmax_published_values_and_transport_identity(self):
        elf, layout = fpu_minmax_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-minmax-reference.json").read_text())
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(hashlib.sha256((ROOT / "tests/fpu_minmax_fixture.py").read_bytes()).hexdigest(),
                         frozen["fixture_generator_sha256"])
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        raw = minmax_expected_mailbox(frozen, layout)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(raw), 13952)
        self.assertEqual(len(layout["cases"]), 432)
        self.assertEqual({c["fd"] for c in layout["cases"]}, {1, 2, 3})
        self.assertFalse(frozen["provenance"]["physical_execution_of_our_fixture"])
        self.assertFalse(frozen["provenance"]["numeric_model_used_for_expectations"])
        self.assertTrue(frozen["provenance"]["not_physical_flags_observations"])
        for case in layout["cases"]:
            at = case["offset"]
            self.assertEqual(raw[at + 24:at + 32], b"\xA5" * 8)
        self.assertEqual(raw[-64:], b"\xA5" * 64)
        with self.assertRaises(AssertionError):
            minmax_expected_mailbox({**frozen, "observations_sha256": "0" * 64}, layout)

    def test_exit_does_not_replace_frame_limit_stop(self):
        with self.assertRaisesRegex(ValueError, "frame-limit stop"):
            read_mailbox(self.log.replace("frame limit reached", "Exit"), self.layout, 2)

    def test_rsqrt_numeric_oracle_does_not_include_observed_flags(self):
        elf, layout = fpu_rsqrt_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-rsqrt-reference.json").read_text())
        raw = struct.pack(f"<{len(frozen['mailbox_words'])}I", *(int(w, 16) for w in frozen["mailbox_words"]))
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        self.assertEqual(layout, frozen["layout"])
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(layout["cases"]), 125)
        self.assertFalse(frozen["provenance"]["numeric_model_used_for_expectations"])
        for case in layout["cases"]:
            at = case["offset"]
            self.assertEqual(raw[at + 8:at + 16], b"\xA5" * 8)
            self.assertEqual(raw[at + 4:at + 8], bytes(4) if case["form"] == "loop" else b"\xA5" * 4)

    def test_divunit_console_fixture_identity_and_intermediate_roots(self):
        elf, layout = fpu_divunit_fixture()
        frozen = json.loads((ROOT / "tests/fixtures/fpu-divunit-reference.json").read_text())
        observed = json.loads((ROOT / "tests/fixtures/fpu-divunit-observations.json").read_text())
        self.assertFalse(observed["provenance"]["numeric_model_used_for_expectations"])
        self.assertEqual(hashlib.sha256(elf).hexdigest(), frozen["elf_sha256"])
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        self.assertEqual(hashlib.sha256(canonical).hexdigest(), frozen["layout_canonical_sha256"])
        raw = divunit_expected_mailbox(frozen, layout)
        self.assertEqual(hashlib.sha256(raw).hexdigest(), frozen["mailbox_sha256"])
        self.assertEqual(len(layout["cases"]), 359)
        self.assertEqual(sum(c["bytes_written"] // 4 for c in layout["cases"]), 380)
        self.assertEqual(sum(c["op"] == "two_step" for c in layout["cases"]), 21)
        for case in layout["cases"]:
            at, size = case["offset"], case["bytes_written"]
            self.assertEqual(raw[at + size:at + 16], b"\xA5" * (16 - size))
            if case["op"] == "two_step":
                row = observed["observations"]["witnesses"][case["observation"]]
                self.assertEqual(struct.unpack_from("<I", raw, at + 4)[0], int(row[3], 16))

    def test_last_incomplete_dump_is_refused(self):
        with self.assertRaisesRegex(ValueError, "Incomplete PEEK"):
            read_mailbox(self.log + self.log.splitlines()[1] + "\n", self.layout, 2)

    def test_done_and_untranslated_code_are_checked(self):
        with self.assertRaisesRegex(ValueError, "fixture mailbox"):
            read_mailbox(self.log.replace("52454131", "00000000"), self.layout, 2)
        with self.assertRaisesRegex(ValueError, "untranslated code"):
            read_mailbox(self.log + "[ee] no translated code\n", self.layout, 2)

    def test_pine_fragmented_reply_and_request_framing(self):
        expected = struct.pack("<Q", 0x0102030405060708)
        peer = PinePeer(struct.pack("<I", 13) + b"\0" + expected)
        command = struct.pack("<BI", 3, 0x102000)
        self.assertEqual(CAPTURE.request(peer, command), expected)
        self.assertEqual(peer.sent, struct.pack("<I", 9) + command)

    def test_pine_failure_truncation_and_oversize_are_refused(self):
        for reply, message in [(struct.pack("<I", 5) + b"\xFF", "refused"),
                               (struct.pack("<I", 13) + b"\0", "EOF"),
                               (struct.pack("<I", 450001), "reply size")]:
            with self.subTest(message=message), self.assertRaisesRegex(RuntimeError, message):
                CAPTURE.request(PinePeer(reply), b"\x0F")


if __name__ == "__main__":
    unittest.main()
