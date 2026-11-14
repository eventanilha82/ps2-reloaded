"""Original RSQRT.S flag-only program; numeric accuracy is a separate open gate."""
import struct
from ee_fixture import DONE, ENTRY, MAILBOX
from synthetic import instruction as ins, make_elf

# Directed flag boundaries. No expected values are computed by this program.
PAIRS = [
    (0x3F800000, 0x3F800000),  # Normal, clears I/D.
    (0x00000000, 0x00000000),  # Invalid without divide-by-zero.
    (0x3F800000, 0x00000000),  # Divide-by-zero without invalid.
    (0x3F800000, 0xBF800000),  # Raw negative Ft.
    (0x3F800000, 0x80000000),  # Negative zero Ft: I and D coexist.
    (0x00000000, 0x80000000),
    (0x80000000, 0x00000000),
    (0x00000001, 0x00000000),  # Flushed numerator is zero.
    (0x3F800000, 0x00000001),  # Flushed divisor is zero.
    (0x3F800000, 0x80000001),
    (0x00000001, 0x3F800000),
    (0x80000001, 0x3F800000),  # Numerator sign does not raise invalid.
    (0x7FFFFFFF, 0x00800000),  # Saturation does not change O/U causes.
    (0x00800000, 0x7FFFFFFF),  # Flush does not change O/U causes.
    (0xFF3CF542, 0x80000000),  # Published 90K hardware flag observation.
    (0x3F80FD6C, 0xBF83566A),  # Published 90K hardware flag observation.
    (0x3F800000, 0xFFFFFFFF),
    (0xBF800000, 0x3F800000),
    (0xBF800000, 0x80000001),
    (0x00000000, 0x80000001),
]


def fixture():
    words = [ins(0x0F, 0, 8, 0x10), ins(0x0D, 8, 8, 0x2000)]
    cases = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def append(index, seed, fd):
        a, b = PAIRS[index]
        offset = 0x40 + len(cases) * 16
        start = ENTRY + len(words) * 4
        if seed is not None:
            words.extend(literal(9, seed))
            words.extend([(0x11 << 26) | (6 << 21) | (9 << 16) | (31 << 11), 0])
        for fpr, value in [(1, a), (2, b)]:
            words.extend(literal(9, value))
            words.extend([(0x11 << 26) | (4 << 21) | (9 << 16) | (fpr << 11), 0])
        words.extend([(0x11 << 26) | (16 << 21) | (2 << 16) | (1 << 11) | (fd << 6) | 0x16, 0,
                      (0x11 << 26) | (2 << 21) | (11 << 16) | (31 << 11), 0,
                      ins(0x2B, 8, 11, offset + 8)])
        tag = "retain" if seed is None else f"seed{seed:08x}"
        cases.append({"name": f"rsqrt-flags-{index:02d}-{tag}-fd{fd}",
                      "group": "fpu-rsqrt-flags", "vector": index, "seed": seed,
                      "fd": fd, "offset": offset, "flag_offset": 8, "bytes_written": 4,
                      "start_pc": start, "end_pc": ENTRY + len(words) * 4})

    for seed in (0, 0x0083C078):
        for index in range(len(PAIRS)):
            append(index, seed, 3)
        append(1, seed, 1)  # fd=fs: zero numerator is overwritten by Fmax.
        append(3, seed, 2)  # fd=ft: negative divisor is overwritten by positive 1.
    append(1, 0, 3)
    append(2, None, 3)
    append(0, None, 3)  # I -> D -> normal: replace causes, retain both stickies.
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
