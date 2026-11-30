"""Published VU1 scalar EFU programs in the shared EE/VIF transport."""
import json
from pathlib import Path
import struct

from dma_fixture import SLOT_BYTES, build
from ee_fixture import DONE

PROGRAMS = Path(__file__).parent / "fixtures/vu-efu-programs.json"


def fixture():
    frozen = json.loads(PROGRAMS.read_text())
    constants = frozen["operand_vectors"]
    assert len(constants) == 16 and len(frozen["programs"]) == 3
    data = [int(word, 16) for vector in constants.values() for word in vector.split()]
    assert len(data) == 64
    load_lower, load_upper = (int(word, 16) for word in frozen["load_vf01_at_zero"].split())
    assert load_lower & 0x7FF == 0
    cases, inputs = [], []
    for opcode, program in frozen["programs"].items():
        tail = [int(word, 16) for pair in [*program, *frozen["common_register_dump_exit_pairs"]]
                for word in pair.split()]
        for index, operand in enumerate(constants):
            # The original LQ varies only by the 16-byte operand address.
            code = [load_lower | index, load_upper, *tail]
            assert len(code) % 2 == 0 and 0 < len(code) // 2 < 256
            mpg = 0x4A000000 | ((len(code) // 2) << 16)
            packet = [0x01000101, 0x6C100000, *data, mpg, *code, 0x14000000, 0x10000000]
            packet += [0] * (-len(packet) % 4)
            cases.append({"name": f"{opcode} {operand}", "opcode": opcode, "operand": operand,
                          "reference_kind": "published-vu1", "bytes_written": 8,
                          "offset": 0x40 + len(cases) * SLOT_BYTES})
            # Original WAITP/MFP exposes P through VF02.X at the register dump.
            inputs.append((1, 0x10003C00, 0x1100C000, [packet], [(0x1100C220, 0xFFFFFFFF)],
                           1024, 0xCCCCCCCC))
    return build(cases, inputs, read_base=0x160000)


def expected_mailbox(frozen, layout):
    observations = frozen["observations"]
    assert len(observations) == 3 and all(len(values) == 16 for values in observations.values())
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<5I", result, 0, DONE, 1, len(layout["cases"]), layout["words"], 0)
    for case in layout["cases"]:
        word = int(observations[case["opcode"]][case["operand"]], 16)
        struct.pack_into("<2I", result, case["offset"], 0, word)
    return bytes(result)
