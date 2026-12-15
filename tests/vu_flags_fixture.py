"""Original VU1 programs that read MAC and sticky STATUS across entries."""
import struct

from dma_fixture import SLOT_BYTES, build
from ee_fixture import DONE


NOP = 0x80000030, 0x000002FF
READER = 16
JUMP_TARGET = 32
FLUSHE = 0x10000000


def lower(word):
    return word, NOP[1]


def add(source):
    # ADD.xyzw VF03, VF[source], VF00
    return NOP[0], 0x01E00000 | (source << 11) | (3 << 6) | 0x28


def program(pairs):
    # E bit followed by its delay slot.
    return [word for pair in [*pairs, (NOP[0], NOP[1] | 0x40000000), NOP] for word in pair]


def upload(entry, code):
    return [0x4A000000 | ((len(code) // 2) << 16) | entry, *code]


def launch(entry):
    return [0x14000000 | entry, FLUSHE]


def fixture():
    load = [lower(0x01E10000), lower(0x01E20001)]  # LQ.xyzw VF01/02 from qwords 0/1.
    mac = lower(0x36010000)  # FMOR VI01, VI00.
    status = lower(0x2C0200C3)  # FSAND VI02, Z/S and their sticky bits.
    save = [lower(0x0B010020), lower(0x0B020021), lower(0x03E01822)]  # Two ISW.x and one SQ.xyzw.
    read_flags = [mac, status, *save]
    reset = program([load[1], NOP, add(2), lower(0x2A000000), *[NOP] * 5])  # FSSET 0.
    produce = [*load, add(1), *[NOP] * 5]
    mixed = program(produce)
    reader = upload(READER, program(read_flags))
    overwritten = program([*load, add(1), add(2), *[NOP] * 5, mac])
    local = program([*produce, *read_flags])
    branch = program([load[0], lower(0x10050000 | JUMP_TARGET), *[NOP] * 4,
                      add(1), lower(0x48002800), NOP])  # JR VI05 after the flag producer.
    cases = [
        ("reader-loaded-later", [*upload(0, mixed), *launch(0), *reader, *launch(READER)]),
        ("reader-in-another-entry", [*upload(0, mixed), *reader, *launch(0), *launch(READER)]),
        ("sticky-after-mac-overwrite", [*upload(0, overwritten), *reader, *launch(0), *launch(READER)]),
        ("local-reader", [*upload(0, local), *launch(0)]),
        ("pending-across-jump", [*upload(0, branch), *upload(JUMP_TARGET, program(read_flags)), *launch(0)]),
    ]

    rows, inputs = [], []
    # VF01 = (-1, -2, 0, 0.5); VF02 = (2, 2, 2, 2).
    data = [0xBF800000, 0xC0000000, 0, 0x3F000000, *([0x40000000] * 4)]
    for index, (name, body) in enumerate(cases):
        packet = [0x01000101, 0x6C020000, *data, *upload(0, reset), *launch(0), *body]
        packet += [0] * (-len(packet) % 4)
        reads = [(addr, 0xFFFFFFFF) for addr in (0x1100C200, 0x1100C210, 0x1100C220, 0x1100C228)]
        inputs.append((1, 0x10003C00, 0x1100C000, [packet], reads, 1024, 0xCCCCCCCC))
        rows.append({"name": name, "offset": 0x40 + index * SLOT_BYTES, "bytes_written": 20})
    return build(rows, inputs, read_base=0x160000)


def expected_mailbox(frozen, layout):
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<5I", result, 0, DONE, 1, len(layout["cases"]), layout["words"], 0)
    for case in layout["cases"]:
        words = [int(value, 16) for value in frozen["observations"][case["name"]]]
        struct.pack_into("<5I", result, case["offset"], 0, *words)
    return bytes(result)
