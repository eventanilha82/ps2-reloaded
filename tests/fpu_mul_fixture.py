"""Own MUL/MULA EE transport of published results; no numerical model."""
import hashlib
import json
from pathlib import Path
import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf

MAILBOX = 0x120000
OBSERVATIONS = Path(__file__).parent / "fixtures/fpu-mul-observations.json"
ACC_SEED = 0x3E800000


def fixture():
    observed = json.loads(OBSERVATIONS.read_text())["observations"]
    words = [ins(0x0F, 0, 8, MAILBOX >> 16), ins(0x0D, 8, 8, MAILBOX)]
    cases = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def fpr(reg, value):
        return literal(9, value) + [(0x11 << 26) | (4 << 21) | (9 << 16) | (reg << 11), 0]

    def operation(function, fs, ft, fd):
        return (0x11 << 26) | (16 << 21) | (ft << 16) | (fs << 11) | (fd << 6) | function

    def store(reg, offset):
        return [(0x11 << 26) | (10 << 16) | (reg << 11), 0, ins(0x2B, 8, 10, offset)]

    for index, row in enumerate(observed):
        for fd in ((3, 1, 2) if row["op"] == "mul" else (0,)):
            offset = 0x40 + len(cases) * 32
            start = ENTRY + len(words) * 4
            words.extend(fpr(5, ACC_SEED) + fpr(6, 0x80000000) + fpr(7, 0))
            words.extend([operation(0x18, 5, 6, 0), 0])
            words.extend(fpr(1, row["fs"]) + fpr(2, row["ft"]) + fpr(3, 0x1337))
            words.extend([operation(2 if row["op"] == "mul" else 0x1A, 1, 2, fd), 0])
            # Same ACC readout as the original test, without changing ACC.
            words.extend([operation(0x1C, 6, 7, 4), 0])
            words.extend(store(fd if row["op"] == "mul" else 4, offset))
            for reg, at in ((4, 4), (1, 8), (2, 12), (3, 16)):
                words.extend(store(reg, offset + at))
            cases.append({"name": f"{row['op']}-{index:02}-fd{fd}",
                          "observation": index, "op": row["op"], "fd": fd,
                          "offset": offset, "bytes_written": 20,
                          "start_pc": start, "end_pc": ENTRY + len(words) * 4})
    # A normal product must be consistent across EE multiply consumers.
    # Results use literal zero and the already published product, not a model.
    cancel_index = next(i for i, row in enumerate(observed)
                        if row["op"] == "mul" and row["fs"] == 0x3F800000
                        and row["ft"] == 0x3FFFFFFF)
    for name in ("mula-msub", "mula-msuba", "mul-adda-msub", "mula-madd-negative"):
        offset = 0x40 + len(cases) * 32
        start = ENTRY + len(words) * 4
        words.extend(fpr(1, 0x3F800000) + fpr(2, 0x3FFFFFFF) + fpr(3, 0x1337))
        words.extend(fpr(5, 0xBF800000) + fpr(6, 0x80000000) + fpr(7, 0))
        if name == "mul-adda-msub":
            words.extend([operation(2, 1, 2, 3), 0, operation(0x18, 3, 6, 0), 0,
                          operation(0x1D, 1, 2, 5), 0])
            primary = 5
        else:
            words.extend([operation(0x1A, 1, 2, 0), 0])
            if name == "mula-msub":
                words.extend([operation(0x1D, 1, 2, 3), 0])
                primary = 3
            elif name == "mula-msuba":
                words.extend([operation(0x1F, 1, 2, 0), 0])
                primary = 4
            else:
                words.extend([operation(0x1C, 5, 2, 3), 0])
                primary = 3
        words.extend([operation(0x1C, 6, 7, 4), 0])
        words.extend(store(primary, offset))
        for reg, at in ((4, 4), (1, 8), (2, 12), (3, 16)):
            words.extend(store(reg, offset + at))
        cases.append({"name": "coherence-" + name, "coherence": name,
                      "observation": cancel_index, "op": "coherence", "fd": primary,
                      "offset": offset, "bytes_written": 20,
                      "start_pc": start, "end_pc": ENTRY + len(words) * 4})
    words.extend(literal(9, DONE) + [ins(0x2B, 8, 9, 0), ins(4, 0, 0, -1), 0])
    assert len(cases) == 148 and len(words) * 4 < MAILBOX - ENTRY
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
    data = OBSERVATIONS.read_bytes()
    if hashlib.sha256(data).hexdigest() != frozen["observations_sha256"]:
        raise ValueError("MUL observations differ from their reviewed identity")
    observed = json.loads(data)["observations"]
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<4I", result, 0, DONE, 1, len(layout["cases"]), layout["words"])
    for case in layout["cases"]:
        row = observed[case["observation"]]
        if "coherence" in case:
            name = case["coherence"]
            acc = 0 if name == "mula-msuba" else row["expected"]
            fpr3 = (0x1337 if name == "mula-msuba" else
                    row["expected"] if name == "mul-adda-msub" else 0)
            struct.pack_into("<5I", result, case["offset"], 0, acc,
                             row["fs"], row["ft"], fpr3)
            continue
        fpr = [row["fs"], row["ft"], 0x1337]
        acc = row["expected"] if row["op"] == "mula" else ACC_SEED
        if row["op"] == "mul":
            fpr[case["fd"] - 1] = row["expected"]
        # Numeric columns are published; register/ACC preservation is an own contract.
        struct.pack_into("<5I", result, case["offset"], row["expected"], acc, *fpr)
    return bytes(result)
