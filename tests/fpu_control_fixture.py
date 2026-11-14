"""Original FCR transfer program; expected observations live in a separate oracle."""
import struct

from ee_fixture import DONE, ENTRY, MAILBOX
from synthetic import instruction as ins, make_elf

# Inputs correspond to published ps2autotests FCR observations. No outcome is
# calculated here; every register read goes through an actual EE executor.
WRITES = [
    ("zero", 0), ("rounding", 3), ("sticky", 0x7C), ("enables", 0xF80),
    ("causes", 0x1F000), ("cause17", 0x20000), ("fixed24", 0x1000000),
    ("flush22", 0x400000), ("flush21", 0x200000), ("condition", 0x800000),
    ("conditions-high", 0xFE000000), ("reserved", 0x1C0000),
]


def fixture():
    words = [ins(0x0F, 0, 8, 0x10), ins(0x0D, 8, 8, 0x2000)]
    cases = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def append(name, value, read_reg, *, readonly_write=False):
        offset = 0x40 + len(cases) * 16
        start = ENTRY + len(words) * 4
        words.extend(literal(9, value))
        words.extend([(0x11 << 26) | (6 << 21) | (9 << 16) | (31 << 11), 0])
        if readonly_write:
            words.extend(literal(9, 0xDEADBEEF))
            words.extend([(0x11 << 26) | (6 << 21) | (9 << 16), 0])
        words.extend([(0x11 << 26) | (2 << 21) | (10 << 16) | (read_reg << 11), 0,
                      ins(0x3F, 8, 10, offset),
                      (0x11 << 26) | (2 << 21) | (11 << 16) | (31 << 11), 0,
                      ins(0x2B, 8, 11, offset + 8)])
        cases.append({"name": name, "group": "fcr-control", "offset": offset,
                      "bytes_written": 12, "start_pc": start,
                      "end_pc": ENTRY + 4 * len(words)})

    for seed_name, seed in (("zero", 0), ("sticky", 0x7C)):
        for reg in range(32):
            append(f"read-{seed_name}-fcr{reg}", seed, reg)
    for name, value in WRITES:
        append("write-" + name, value, 31)
    append("fcr0-readonly", 0, 0, readonly_write=True)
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
