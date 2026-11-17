"""Original EE transport of published divide-unit observations; no FP model."""
import json
from pathlib import Path
import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf

OBSERVATIONS = Path(__file__).parent / "fixtures/fpu-divunit-observations.json"
MAILBOX = 0x120000


def fixture():
    observed = json.loads(OBSERVATIONS.read_text())["observations"]
    words = [ins(0x0F, 0, 8, MAILBOX >> 16), ins(0x0D, 8, 8, MAILBOX)]
    cases = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def append(family, index, op, fs, ft):
        offset = 0x40 + len(cases) * 16
        start = ENTRY + len(words) * 4
        words.extend([(0x11 << 26) | (6 << 21) | (31 << 11), 0])  # Clear FCR31.
        for fpr, value in ((1, fs), (2, ft)):
            words.extend(literal(9, int(value, 16)))
            words.extend([(0x11 << 26) | (4 << 21) | (9 << 16) | (fpr << 11), 0])
        divisor = 2
        if op == "two_step":
            # Read the intermediate 24-bit root and then use that FPR in DIV.S.
            words.extend([(0x11 << 26) | (16 << 21) | (2 << 16) | (4 << 6) | 4, 0,
                          (0x11 << 26) | (9 << 16) | (4 << 11), 0,
                          ins(0x2B, 8, 9, offset + 4)])
            divisor = 4
        function = {"div": 3, "sqrt": 4, "rsqrt": 0x16, "two_step": 3}[op]
        words.extend([(0x11 << 26) | (16 << 21) | (divisor << 16) | (1 << 11) | (3 << 6) | function, 0,
                      (0x11 << 26) | (10 << 16) | (3 << 11), 0,
                      ins(0x2B, 8, 10, offset)])
        cases.append({"name": f"{family}-{index:02}-{op}", "family": family,
                      "observation": index, "op": op, "offset": offset,
                      "bytes_written": 8 if op == "two_step" else 4,
                      "start_pc": start, "end_pc": ENTRY + len(words) * 4})

    for family in ("console", "witnesses"):
        for index, row in enumerate(observed[family]):
            for op in (("div", "sqrt", "rsqrt", "two_step") if family == "witnesses" else ("div", "sqrt", "rsqrt")):
                append(family, index, op, row[0], row[1])
    for index, row in enumerate(observed["laws"]):
        append("laws", index, row[0], row[1], row[2])
    words.extend(literal(9, DONE) + [ins(0x2B, 8, 9, 0), ins(4, 0, 0, -1), 0])
    assert len(cases) == 359 and len(words) * 4 < MAILBOX - ENTRY
    length = 0x40 + len(cases) * 16
    file_bytes = MAILBOX - ENTRY + length
    data = make_elf()
    data.extend(bytes(0x100 + file_bytes - len(data)))
    struct.pack_into("<8I", data, 52, 1, 0x100, ENTRY, ENTRY,
                     file_bytes, (file_bytes + 0xFFF) & ~0xFFF, 7, 16)
    struct.pack_into(f"<{len(words)}I", data, 0x100, *words)
    at = 0x100 + MAILBOX - ENTRY
    data[at:at + length] = b"\xA5" * length
    struct.pack_into("<4I", data, at, 0, 1, len(cases), len(words))
    return data, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length,
                  "done": DONE, "words": len(words), "cases": cases}


def expected_mailbox(frozen, layout):
    """Expand captured words and own transport canaries without arithmetic."""
    import hashlib
    data = OBSERVATIONS.read_bytes()
    assert hashlib.sha256(data).hexdigest() == frozen["observations_sha256"]
    observed = json.loads(data)
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<4I", result, 0, DONE, 1, len(layout["cases"]), layout["words"])
    for case in layout["cases"]:
        family, op = case["family"], case["op"]
        row = dict(zip(observed["columns"][family], observed["observations"][family][case["observation"]]))
        values = [int(row["result" if family == "laws" else op], 16)]
        if op == "two_step":
            values.append(int(row["sqrt"], 16))
        assert len(values) * 4 == case["bytes_written"]
        struct.pack_into(f"<{len(values)}I", result, case["offset"], *values)
    return bytes(result)
