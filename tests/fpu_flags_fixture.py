"""Own EE transport of seven published FCR31 exception observations."""
import json
from pathlib import Path
import struct

from ee_fixture import DONE, ENTRY, MAILBOX
from synthetic import instruction as ins, make_elf

OBSERVATIONS = Path(__file__).parent / "fixtures/fpu-flags-observations.json"


def fixture():
    rows = json.loads(OBSERVATIONS.read_text())["observations"]
    words = [ins(0x0F, 0, 8, MAILBOX >> 16), ins(0x0D, 8, 8, MAILBOX)]
    cases = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def fpr(reg, value):
        return literal(9, value) + [(0x11 << 26) | (4 << 21) | (9 << 16) | (reg << 11), 0]

    for index, row in enumerate(rows):
        offset = 0x40 + index * 16
        start = ENTRY + 4 * len(words)
        words.extend(fpr(1, row["a"]) + fpr(2, row["b"]))
        words.extend([(0x11 << 26) | (6 << 21) | (31 << 11), *([0] * 32)])
        words.extend([(0x11 << 26) | (2 << 21) | (10 << 16) | (31 << 11),
                      *([0] * 32), ins(0x3F, 8, 10, offset)])
        words.extend([(0x11 << 26) | (16 << 21) | (row["ft"] << 16)
                      | (row["fs"] << 11) | (row["fd"] << 6) | row["function"], *([0] * 32)])
        words.extend([(0x11 << 26) | (2 << 21) | (10 << 16) | (31 << 11),
                      *([0] * 32), ins(0x3F, 8, 10, offset + 8)])
        cases.append({"name": row["name"], "offset": offset, "bytes_written": 16,
                      "start_pc": start, "end_pc": ENTRY + 4 * len(words)})
    words.extend(literal(9, DONE) + [ins(0x2B, 8, 9, 0), ins(4, 0, 0, -1), 0])
    if len(cases) != 7 or len(words) * 4 >= 0x2000:
        raise ValueError("Published FCR fixture exceeds its reviewed layout")
    elf = make_elf()
    elf.extend(bytes(0x3100 - len(elf)))
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, 0x3000, 0x4000, 7, 16)
    struct.pack_into(f"<{len(words)}I", elf, 0x100, *words)
    length = 0x40 + 16 * len(cases)
    elf[0x2100:0x2100 + length] = b"\xA5" * length
    struct.pack_into("<4I", elf, 0x2100, 0, 1, len(cases), len(words))
    return elf, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length,
                 "done": DONE, "words": len(words), "cases": cases}
