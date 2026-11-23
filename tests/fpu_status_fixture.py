"""Own literal EE status/alias controls, separate from console observations."""
import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf

MAILBOX = 0x120000
SEQUENCE = [
    ("overflow", 0x02, 0x7FFFFFFF, 0x7FFFFFFF),
    ("normal-after-overflow", 0x00, 0x3F800000, 0x3F800000),
    ("underflow-after-overflow", 0x02, 0x00800000, 0x3F000000),
    ("exact-zero-after-underflow", 0x01, 0x3F800000, 0x3F800000),
    ("negative-underflow", 0x02, 0x80800000, 0x3F000000),
    ("denormal-input", 0x02, 1, 0x3F800000),
    ("zero-input", 0x02, 0, 0x3F800000),
]


def fixture():
    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def fpr(reg, value):
        return literal(9, value) + [(0x11 << 26) | (4 << 21) | (9 << 16) | (reg << 11), 0]

    words = literal(8, MAILBOX)
    cases = []
    programs = [(f"{op}-fd{fd}", fn, 0xBF800000, 0x3F800000, fd, 0x0083C078)
                for op, fn in [("abs", 0x05), ("neg", 0x07), ("max", 0x28), ("min", 0x29)]
                for fd in (1, 2, 3)]
    programs += [(name, fn, a, b, 3, 0 if i == 0 else None)
                 for i, (name, fn, a, b) in enumerate(SEQUENCE)]
    for name, fn, a, b, fd, seed in programs:
        offset = 0x40 + len(cases) * 32
        start = ENTRY + len(words) * 4
        for reg, value in ((1, a), (2, b), (3, 0x1337)):
            words.extend(fpr(reg, value))
        if seed is not None:
            words.extend(literal(9, seed) + [(0x11 << 26) | (6 << 21) | (9 << 16) | (31 << 11), *([0] * 32)])
        words.extend([(0x11 << 26) | (2 << 21) | (10 << 16) | (31 << 11),
                      *([0] * 32), ins(0x3F, 8, 10, offset)])
        words.extend([(0x11 << 26) | (16 << 21) | (2 << 16) | (1 << 11) | (fd << 6) | fn,
                      *([0] * 32), (0x11 << 26) | (2 << 21) | (10 << 16) | (31 << 11),
                      *([0] * 32), ins(0x3F, 8, 10, offset + 8)])
        for reg in (1, 2, 3):
            words.extend([(0x11 << 26) | (10 << 16) | (reg << 11), 0,
                          ins(0x2B, 8, 10, offset + 12 + reg * 4)])
        cases.append({"name": name, "function": fn, "fd": fd, "a": a, "b": b, "seed": seed,
                      "offset": offset, "bytes_written": 28, "start_pc": start,
                      "end_pc": ENTRY + len(words) * 4})
    words.extend(literal(9, DONE) + [ins(0x2B, 8, 9, 0), ins(4, 0, 0, -1), 0])
    if len(cases) != 19 or len(words) * 4 >= MAILBOX - ENTRY:
        raise ValueError("Own status fixture exceeds its reviewed layout")
    length = 0x40 + 32 * len(cases) + 64
    size = MAILBOX - ENTRY + length
    elf = make_elf()
    elf.extend(bytes(0x100 + size - len(elf)))
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, size, (size + 0xFFF) & ~0xFFF, 7, 16)
    struct.pack_into(f"<{len(words)}I", elf, 0x100, *words)
    at = 0x100 + MAILBOX - ENTRY
    elf[at:at + length] = b"\xA5" * length
    struct.pack_into("<4I", elf, at, 0, 1, len(cases), len(words))
    return elf, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length,
                 "done": DONE, "words": len(words), "cases": cases}
