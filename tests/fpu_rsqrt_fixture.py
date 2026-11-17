"""Original RSQRT numeric transfer fixture; hardware-derived expectations are separate.

All 39 operand rows are from pinned ISC ps2autotests. Aliases, delay slots,
loops and canaries are original projections; this program never stores FCR31.
"""
import struct
from ee_fixture import DONE, ENTRY, MAILBOX
from synthetic import instruction as ins, make_elf

PAIRS = [
    (0x00000000, 0x00000000),
    (0x00000000, 0x80000000),
    (0x80000000, 0x00000000),
    (0x80000000, 0x80000000),
    (0x00000000, 0x3F800000),
    (0x3F800000, 0x3F800000),
    (0x3F800000, 0x00000000),
    (0x40000000, 0x40000000),
    (0x40400000, 0x3F800000),
    (0x40400000, 0x40400000),
    (0x7FFFFFFF, 0x7FFFFFFF),
    (0x7FFFFFFF, 0xFFFFFFFF),
    (0xFFFFFFFF, 0x7FFFFFFF),
    (0xFFFFFFFF, 0xFFFFFFFF),
    (0x7FFFFFFF, 0x00000000),
    (0x00000000, 0x7FFFFFFF),
    (0x00000000, 0x7F800000),
    (0x7F800000, 0x7F800000),
    (0xFF800000, 0x7F800000),
    (0x3F800000, 0x41C80000),
    (0x40A00000, 0x41C80000),
    (0x41C80000, 0x41C80000),
    (0x00000000, 0x00000000),
    (0x00000000, 0x80000000),
    (0x3F800000, 0x3F800000),
    (0x3F800000, 0xBF800000),
    (0x3FFFFFFF, 0x3F800000),
    (0x7F800001, 0x3F800000),
    (0x00000001, 0x3F800000),
    (0x3F800000, 0x3FFFFFFF),
    (0x3F800000, 0x7F800001),
    (0x3F800000, 0x00000001),
    (0x7FFFFFFF, 0x3F800000),
    (0xFFFFFFFF, 0x3F800000),
    (0x3F800000, 0x7FFFFFFF),
    (0x3F800000, 0xFFFFFFFF),
    (0x7FFFFFFF, 0x7FFFFFFF),
    (0xFFFFFFFF, 0xFFFFFFFF),
    (0x00001337, 0xDEADBEEF),
]


def fixture():
    words = [ins(0x0F, 0, 8, MAILBOX >> 16), ins(0x0D, 8, 8, MAILBOX)]
    words += [(0x11 << 26) | (6 << 21) | (31 << 11), 0]  # CTC1 zero, FCR31
    cases = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def append(index, fd, form):
        a, b = PAIRS[index]
        offset = 0x40 + len(cases) * 16
        start = ENTRY + len(words) * 4
        for fpr, value in [(1, a), (2, b)]:
            words.extend(literal(9, value))
            words.extend([(0x11 << 26) | (4 << 21) | (9 << 16) | (fpr << 11), 0])
        opcode = (0x11 << 26) | (16 << 21) | (2 << 16) | (1 << 11) | (fd << 6) | 0x16
        if form == "delay":
            words.extend([ins(4, 0, 0, 1), opcode, 0])
        elif form == "loop":
            assert fd == 3
            words.append(ins(9, 0, 12, 4))
            loop = len(words)
            words.extend([opcode, 0, ins(9, 12, 12, -1)])
            words.extend([ins(5, 12, 0, loop - len(words) - 1), 0])
        else:
            words.extend([opcode, 0])
        words.extend([(0x11 << 26) | (10 << 16) | (fd << 11), 0,
                      ins(0x2B, 8, 10, offset)])
        if form == "loop":
            words.append(ins(0x2B, 8, 12, offset + 4))
        cases.append({"name": f"rsqrt-{index:02d}-fd{fd}-{form}", "vector": index,
                      "fd": fd, "form": form, "offset": offset,
                      "start_pc": start, "end_pc": ENTRY + len(words) * 4})

    for index in range(len(PAIRS)):
        for fd in [3, 1, 2]:
            append(index, fd, "plain")
    for index in [19, 30]:
        for fd in [3, 1, 2]:
            append(index, fd, "delay")
        append(index, 3, "loop")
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
