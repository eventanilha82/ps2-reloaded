"""Original EE transport around ISC ps2autotests CLIP programs; no VU model.

Program words/data derive from the pinned original assembler and test runner.
See licenses/ps2autotests-ISC.txt. Expected observations live in another file.
"""
import hashlib
import json
from pathlib import Path
import struct

from dma_fixture import MAILBOX, SLOT_BYTES, build
from ee_fixture import DONE

PROGRAMS = Path(__file__).parent / "fixtures/vu-clip-programs.json"


def fixture():
    frozen = json.loads(PROGRAMS.read_text())
    data = bytearray(frozen["data_bytes"])
    for span in frozen["data_ranges"]:
        values = [int(span["word"], 16)] * span["repeat"]
        struct.pack_into(f"<{len(values)}I", data, span["byte_offset"], *values)
    assert len(data) == 4096 and hashlib.sha256(data).hexdigest() == frozen["data_sha256"]
    data_words = list(struct.unpack("<1024I", data))
    assert len(frozen["programs"]) == 16
    cases, inputs = [], []
    for unit in (0, 1):
        for index, program in enumerate(frozen["programs"]):
            assert program["index"] == index
            # Seed the cleared condition. This is not a claim of equivalence
            # between the whole original CTC2 pipeline state and this prelude.
            code = [0x22000000, 0x000002FF] + [0x80000030, 0x000002FF] * 4
            code += [int(word, 16) for pair in program["microcode_pairs"] for word in pair.split()]
            assert len(code) % 2 == 0 and len(code) < 1024
            code += [0] * (1024 - len(code))
            packet = [0x01000101, 0x6C000000, *data_words,
                      0x4A000000, *code[:512], 0x4A000100, *code[512:], 0x14000000]
            packet += [0] * (-len(packet) % 4)
            vu, vif = 0x11004000 + unit * 0x8000, 0x10003800 + unit * 0x400
            reads = [(vu + 0x100 + vi * 16, 0xFFFFFFFF) for vi in program["observed_vi"]]
            name = f"basic-{index:02}" if index < 14 else "multi" if index == 14 else "multi-2"
            cases.append({"name": f"vu{unit}-{name}", "program_index": index, "unit": unit,
                          "reference_kind": "published-vu0" if unit == 0 else "same-ISA-unit1-projection",
                          "offset": 0x40 + len(cases) * SLOT_BYTES, "bytes_written": 4 * (1 + len(reads))})
            inputs.append((unit, vif, vu, [packet], reads, 1024, 0))
    return build(cases, inputs, read_base=0x160000)


def expected_mailbox(frozen, layout):
    """Expand published VU0 values and their explicit VU1 projections."""
    assert len(frozen["observations"]) == 16 and len(layout["cases"]) == 32
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<4I", result, 0, DONE, 1, len(layout["cases"]), layout["words"])
    struct.pack_into("<I", result, 16, 0)  # Own bounded-DMA timeout contract.
    for case in layout["cases"]:
        record = frozen["observations"][case["program_index"]]
        values = [0] + [int(word, 16) for word in record["words"]]  # Own initial VPS=0 contract.
        assert len(values) * 4 == case["bytes_written"]
        struct.pack_into(f"<{len(values)}I", result, case["offset"], *values)
    return bytes(result)
