"""Original EE DIV.S program; published outcomes are frozen separately."""
import struct
from ee_fixture import DONE, ENTRY, MAILBOX
from synthetic import instruction as ins, make_elf

# Inputs selected from pinned ISC ps2autotests muldiv/shared.h observations.
# Expected results are not calculated by this generator.
PAIRS = [
    (0x00000000, 0x00000000),  # 0: 00000000/+0.00, 00000000/+0.00
    (0x00000000, 0x80000000),  # 1: 00000000/+0.00, 80000000/-0.00
    (0x80000000, 0x00000000),  # 2: 80000000/-0.00, 00000000/+0.00
    (0x80000000, 0x80000000),  # 3: 80000000/-0.00, 80000000/-0.00
    (0x00000000, 0x3F800000),  # 4: 00000000/+0.00, 3f800000/+1.00
    (0x3F800000, 0x3F800000),  # 5: 3f800000/+1.00, 3f800000/+1.00
    (0x3F800000, 0x00000000),  # 6: 3f800000/+1.00, 00000000/+0.00
    (0x40000000, 0x40000000),  # 7: 40000000/+2.00, 40000000/+2.00
    (0x40400000, 0x3F800000),  # 8: 40400000/+3.00, 3f800000/+1.00
    (0x40400000, 0x40400000),  # 9: 40400000/+3.00, 40400000/+3.00
    (0x7FFFFFFF, 0x7FFFFFFF),  # 10: 7fffffff/+NaN, 7fffffff/+NaN
    (0x7FFFFFFF, 0xFFFFFFFF),  # 11: 7fffffff/+NaN, ffffffff/-NaN
    (0xFFFFFFFF, 0x7FFFFFFF),  # 12: ffffffff/-NaN, 7fffffff/+NaN
    (0xFFFFFFFF, 0xFFFFFFFF),  # 13: ffffffff/-NaN, ffffffff/-NaN
    (0x7FFFFFFF, 0x00000000),  # 14: 7fffffff/+NaN, 00000000/+0.00
    (0x00000000, 0x7FFFFFFF),  # 15: 00000000/+0.00, 7fffffff/+NaN
    (0x00000000, 0x7F800000),  # 16: 00000000/+0.00, 7f800000/+NaN
    (0x7F800000, 0x7F800000),  # 17: 7f800000/+NaN, 7f800000/+NaN
    (0xFF800000, 0x7F800000),  # 18: ff800000/-NaN, 7f800000/+NaN
    (0x00000000, 0x00000000),  # 19: CF_ZERO, CF_ZERO
    (0x00000000, 0x80000000),  # 20: CF_ZERO, CF_NEGZERO
    (0x3F800000, 0x3F800000),  # 21: CF_ONE, CF_ONE
    (0x3F800000, 0xBF800000),  # 22: CF_ONE, CF_NEGONE
    (0x3FFFFFFF, 0x3F800000),  # 23: CF_MAX_MANTISSA, CF_ONE
    (0x7F800001, 0x3F800000),  # 24: CF_MAX_EXP, CF_ONE
    (0x00000001, 0x3F800000),  # 25: CF_MIN_EXP, CF_ONE
    (0x3F800000, 0x3FFFFFFF),  # 26: CF_ONE, CF_MAX_MANTISSA
    (0x3F800000, 0x7F800001),  # 27: CF_ONE, CF_MAX_EXP
    (0x3F800000, 0x00000001),  # 28: CF_ONE, CF_MIN_EXP
    (0x7FFFFFFF, 0x3F800000),  # 29: CF_MAX, CF_ONE
    (0xFFFFFFFF, 0x3F800000),  # 30: CF_MIN, CF_ONE
    (0x3F800000, 0x7FFFFFFF),  # 31: CF_ONE, CF_MAX
    (0x3F800000, 0xFFFFFFFF),  # 32: CF_ONE, CF_MIN
    (0x7FFFFFFF, 0x7FFFFFFF),  # 33: CF_MAX, CF_MAX
    (0xFFFFFFFF, 0xFFFFFFFF),  # 34: CF_MIN, CF_MIN
    (0x00001337, 0xDEADBEEF),  # 35: CF_GARBAGE1, CF_GARBAGE2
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
        words.extend(literal(9, seed))
        words.extend([(0x11 << 26) | (6 << 21) | (9 << 16) | (31 << 11), 0])
        for fpr, value in [(1, a), (2, b)]:
            words.extend(literal(9, value))
            words.extend([(0x11 << 26) | (4 << 21) | (9 << 16) | (fpr << 11), 0])
        words.extend([(0x11 << 26) | (16 << 21) | (2 << 16) | (1 << 11) | (fd << 6) | 3, 0,
                      (0x11 << 26) | (10 << 16) | (fd << 11), 0, ins(0x3F, 8, 10, offset),
                      (0x11 << 26) | (2 << 21) | (11 << 16) | (31 << 11), 0,
                      ins(0x2B, 8, 11, offset + 8)])
        cases.append({"name": f"div-{index:02d}-seed{seed:08x}-fd{fd}", "group": "fpu-div",
                      "vector": index, "seed": seed, "fd": fd, "offset": offset,
                      "bytes_written": 12, "start_pc": start, "end_pc": ENTRY + len(words) * 4})

    for seed in (0, 0x0083C078):
        for index in range(len(PAIRS)):
            append(index, seed, 3)
        for fd in (1, 2):
            append(6, seed, fd)  # Destination aliases the numerator/divisor.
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
