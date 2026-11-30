"""Bounded EE/VIF transport for ISC ps2autotests FDIV/WAITQ programs."""
import json
from pathlib import Path
import struct

from dma_fixture import SLOT_BYTES, build
from ee_fixture import DONE

PROGRAMS = Path(__file__).parent / "fixtures/vu-fdiv-programs.json"
CONTROL_NAME = "own-div-waitq-input-control"
CONTROL_WORDS = (0, 0, 0, 0x3F800000, 0, 0, 0, 0x3D800000, 0, 0, 0, 0x3D800000)


def fixture():
    frozen = json.loads(PROGRAMS.read_text())
    programs = frozen["programs"]
    assert len(programs) == 27
    [original] = [program for program in programs if program["name"] == "DIV single waitq"]
    immediate = "40800000 800002ff"  # LOI 4.0 paired with upper NOP.
    assert original["pairs"].count(immediate) == 1
    control = {**original, "name": CONTROL_NAME,
               "pairs": ["41800000 800002ff" if pair == immediate else pair for pair in original["pairs"]]}
    tail = frozen["common_register_dump_exit_pairs"]
    cases, inputs = [], []
    for unit in (0, 1):
        vu, vif = 0x11004000 + unit * 0x8000, 0x10003800 + unit * 0x400
        reference = "published-vu0" if unit == 0 else "same-ISA-unit1-projection"
        for program in [*programs, control]:
            name, registers = program["name"], program["observed_vf"]
            code = [int(word, 16) for pair in [*program["pairs"], *tail] for word in pair.split()]
            assert len(code) <= 1024 and len(code) % 2 == 0
            code += [0] * (1024 - len(code))
            # Two MPG writes define the first 4 KiB of micro memory. MSCAL
            # runs the program inline; the driver checks DMA before reading.
            packet = [0x4A000000, *code[:512], 0x4A000100, *code[512:], 0x14000000, 0x10000000]
            reads = [(vu + 0x200 + vf * 16 + lane * 4, 0xFFFFFFFF) for vf in registers for lane in range(4)]
            cases.append({"name": f"vu{unit}-{name}", "program": name, "unit": unit, "observed_vf": registers,
                          "reference_kind": "own-input-control" if name == CONTROL_NAME else reference,
                          "offset": 0x40 + len(cases) * SLOT_BYTES, "bytes_written": 4 * (1 + len(reads))})
            inputs.append((unit, vif, vu, [packet], reads, 1024, 0xCCCCCCCC))
    return build(cases, inputs, read_base=0x160000)


def expected_mailbox(frozen, layout):
    """Expand published vector rows; the changed LOI has its own expected values."""
    observations = frozen["observations"]
    assert len(observations) == 27 and sum(map(len, observations.values())) == 321
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<5I", result, 0, DONE, 1, len(layout["cases"]), layout["words"], 0)
    for case in layout["cases"]:
        if case["program"] == CONTROL_NAME:
            assert case["observed_vf"] == [1, 2, 3]
            words = CONTROL_WORDS
        else:
            rows = [row.split() for row in observations[case["program"]]]
            assert [int(vf) for vf, *_ in rows] == case["observed_vf"]
            assert all(len(row) == 5 for row in rows)
            words = tuple(int(word, 16) for _, *lanes in rows for word in lanes)
        assert case["bytes_written"] == 4 * (len(words) + 1)
        struct.pack_into(f"<{len(words) + 1}I", result, case["offset"], 0, *words)
    return bytes(result)
