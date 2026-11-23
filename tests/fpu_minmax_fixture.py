"""Own EE MIN/MAX transport of published values; no numerical model."""
import hashlib
import json
from pathlib import Path
import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf

MAILBOX = 0x120000
OBSERVATIONS = Path(__file__).parent / "fixtures/fpu-minmax-observations.json"


def fixture():
    observed = json.loads(OBSERVATIONS.read_text())
    words = [ins(0x0F, 0, 8, MAILBOX >> 16), ins(0x0D, 8, 8, MAILBOX)]
    cases = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def append(index, row, seed, fd):
        offset = 0x40 + len(cases) * 32
        start = ENTRY + len(words) * 4
        words.extend(literal(9, seed) + [
            (0x11 << 26) | (6 << 21) | (9 << 16) | (31 << 11), 0,
            (0x11 << 26) | (2 << 21) | (10 << 16) | (31 << 11), 0,
            ins(0x2B, 8, 10, offset + 4)])
        for fpr, value in ((1, row["a"]), (2, row["b"]), (3, 0x1337)):
            words.extend(literal(9, value) + [
                (0x11 << 26) | (4 << 21) | (9 << 16) | (fpr << 11), 0])
        function = 0x28 if row["op"] == "max" else 0x29
        words.extend([
            (0x11 << 26) | (16 << 21) | (2 << 16) | (1 << 11) | (fd << 6) | function, 0,
            (0x11 << 26) | (10 << 16) | (fd << 11), 0, ins(0x2B, 8, 10, offset),
            (0x11 << 26) | (2 << 21) | (10 << 16) | (31 << 11), 0,
            ins(0x2B, 8, 10, offset + 8)])
        for fpr, at in ((1, 12), (2, 16), (3, 20)):
            words.extend([(0x11 << 26) | (10 << 16) | (fpr << 11), 0,
                          ins(0x2B, 8, 10, offset + at)])
        cases.append({"name": f"{row['op']}-{index:02}-seed{seed:08x}-fd{fd}",
                      "op": row["op"], "observation": index, "seed": seed, "fd": fd,
                      "offset": offset, "bytes_written": 24, "start_pc": start,
                      "end_pc": ENTRY + len(words) * 4})

    for seed in (0, 0x0083C078):
        for index, row in enumerate(observed):
            for fd in (3, 1, 2):
                append(index, row, seed, fd)
    words.extend(literal(9, DONE) + [ins(0x2B, 8, 9, 0), ins(4, 0, 0, -1), 0])
    assert len(cases) == 432 and len(words) * 4 < MAILBOX - ENTRY
    length = 0x40 + len(cases) * 32 + 64
    file_bytes = MAILBOX - ENTRY + length
    data = make_elf()
    data.extend(bytes(0x100 + file_bytes - len(data)))
    struct.pack_into("<8I", data, 52, 1, 0x100, ENTRY, ENTRY, file_bytes,
                     (file_bytes + 0xFFF) & ~0xFFF, 7, 16)
    struct.pack_into(f"<{len(words)}I", data, 0x100, *words)
    at = 0x100 + MAILBOX - ENTRY
    data[at:at + length] = b"\xA5" * length
    struct.pack_into("<4I", data, at, 0, 1, len(cases), len(words))
    return data, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length,
                  "done": DONE, "words": len(words), "cases": cases}


def expected_mailbox(frozen, layout):
    """Expand literal numerical observations and own preservation contracts."""
    data = OBSERVATIONS.read_bytes()
    assert hashlib.sha256(data).hexdigest() == frozen["observations_sha256"]
    observed = json.loads(data)
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<4I", result, 0, DONE, 1, len(layout["cases"]), layout["words"])
    # Own manual contract: clear O/U; retain sticky, I/D and condition.
    # These are not published MIN/MAX hardware flag observations.
    before = {0: 0x01000001, 0x0083C078: 0x0183C079}
    after = {0: 0x01000001, 0x0083C078: 0x01830079}
    for case in layout["cases"]:
        row = observed[case["observation"]]
        fpr = [row["a"], row["b"], 0x1337]
        fpr[case["fd"] - 1] = row["expected"]
        struct.pack_into("<6I", result, case["offset"], row["expected"],
                         before[case["seed"]], after[case["seed"]], *fpr)
    return bytes(result)
