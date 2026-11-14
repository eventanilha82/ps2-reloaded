"""Original EE SQRT.S transfer program; the oracle is separate."""
import struct
from ee_fixture import DONE, ENTRY, MAILBOX
from synthetic import instruction as ins, make_elf

# All 21 inputs from pinned ISC ps2autotests sqrt observations.
INPUTS = [
    0x00000000,
    0x80000000,
    0x3F800000,
    0x40000000,
    0x40400000,
    0x7FFFFFFF,
    0xFFFFFFFF,
    0x7F800000,
    0xFF800000,
    0x41C80000,
    0x00000000,
    0x80000000,
    0x3F800000,
    0xBF800000,
    0x3FFFFFFF,
    0x7F800001,
    0x00000001,
    0x7FFFFFFF,
    0xFFFFFFFF,
    0x00001337,
    0xDEADBEEF,
]


def fixture():
    words = [ins(0x0F, 0, 8, 0x10), ins(0x0D, 8, 8, 0x2000)]
    cases = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def append(index, seed, fd):
        offset = 0x40 + 16 * len(cases)
        start = ENTRY + 4 * len(words)
        words.extend(literal(9, seed))
        words.extend([(0x11 << 26) | (6 << 21) | (9 << 16) | (31 << 11), 0])
        words.extend(literal(9, INPUTS[index]))
        words.extend([(0x11 << 26) | (4 << 21) | (9 << 16) | (2 << 11), 0,
                      (0x11 << 26) | (16 << 21) | (2 << 16) | (fd << 6) | 4, 0,
                      (0x11 << 26) | (10 << 16) | (fd << 11), 0,
                      ins(0x3F, 8, 10, offset),
                      (0x11 << 26) | (2 << 21) | (11 << 16) | (31 << 11), 0,
                      ins(0x2B, 8, 11, offset + 8)])
        cases.append({"name": f"sqrt-{index:02d}-seed{seed:08x}-fd{fd}",
                      "group": "fpu-sqrt", "vector": index, "seed": seed, "fd": fd,
                      "offset": offset, "bytes_written": 12, "start_pc": start,
                      "end_pc": ENTRY + 4 * len(words)})

    for seed in (0, 0x0083C078):
        for index in range(len(INPUTS)):
            append(index, seed, 3)
        for index in (1, 3):
            append(index, seed, 2)
    words.extend(literal(9, DONE) + [ins(0x2B, 8, 9, 0), ins(4, 0, 0, -1), 0])
    assert len(words) * 4 < 0x2000
    data = make_elf()
    data.extend(bytes(0x3100 - len(data)))
    struct.pack_into("<8I", data, 52, 1, 0x100, ENTRY, ENTRY, 0x3000, 0x4000, 7, 16)
    struct.pack_into(f"<{len(words)}I", data, 0x100, *words)
    length = 0x40 + len(cases) * 16
    data[0x2100:0x2100 + length] = b"\xA5" * length
    struct.pack_into("<4I", data, 0x2100, 0, 1, len(cases), len(words))
    return data, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length,
                  "done": DONE, "words": len(words), "cases": cases}
