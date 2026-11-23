"""Own EE transport of published MAC/Add/Sub values and ACC-history contracts."""
import hashlib
import json
from pathlib import Path
import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf

MAILBOX = 0x120000
OBSERVATIONS = Path(__file__).parent / "fixtures/fpu-accumulator-observations.json"
STATUS_CONTRACT = Path(__file__).parent / "fixtures/fpu-accumulator-status.json"
OP = {"add": 0x00, "sub": 0x01, "mul": 0x02, "adda": 0x18, "suba": 0x19,
      "mula": 0x1A, "madd": 0x1C, "msub": 0x1D, "madda": 0x1E, "msuba": 0x1F}
ACC_WRITERS = {"adda", "suba", "mula", "madda", "msuba"}
MAX, NEGMAX, ONE = 0x7FFFFFFF, 0xFFFFFFFF, 0x3F800000

# Registers1/2=max,3=one,5=negative-max,6=-0,7=+0,8=result,9=temporary.
# These are own state/coherence contracts, not additional console observations.
HISTORIES = [
    ("same-bits-no-overflow", [("adda", 1, 6, 0)], ("msub", 1, 3, 8), 0, MAX),
    ("same-bits-overflow", [("mula", 1, 2, 0)], ("msub", 1, 3, 8), MAX, MAX),
    ("adda-overflow", [("adda", 1, 2, 0)], ("msub", 1, 3, 8), MAX, MAX),
    ("suba-overflow", [("suba", 1, 5, 0)], ("msub", 1, 3, 8), MAX, MAX),
    ("madda-product-overflow", [("madda", 1, 2, 0)], ("msub", 1, 3, 8), MAX, MAX),
    ("msuba-product-overflow", [("msuba", 1, 2, 0)], ("madd", 1, 3, 8), NEGMAX, NEGMAX),
    ("adda-clears-history", [("mula", 1, 2, 0), ("adda", 3, 3, 0)],
     ("msub", 3, 3, 8), ONE, 0x40000000),
    ("suba-clears-history", [("mula", 1, 2, 0), ("suba", 3, 3, 0)],
     ("msub", 3, 3, 8), 0xBF800000, 0),
    ("mula-clears-history", [("mula", 1, 2, 0), ("mula", 3, 3, 0)],
     ("msub", 3, 3, 8), 0, ONE),
    ("mul-FPR-preserves-history", [("mula", 1, 2, 0), ("mul", 3, 3, 9)],
     ("msub", 1, 3, 8), MAX, MAX),
    ("add-FPR-preserves-history", [("mula", 1, 2, 0), ("add", 3, 3, 9)],
     ("msub", 1, 3, 8), MAX, MAX),
    ("sub-FPR-preserves-history", [("mula", 1, 2, 0), ("sub", 3, 3, 9)],
     ("msub", 1, 3, 8), MAX, MAX),
    ("madd-FPR-preserves-ACC", [("mula", 1, 2, 0), ("madd", 5, 2, 9)],
     ("msub", 1, 3, 8), MAX, MAX),
    ("msub-FPR-preserves-ACC", [("mula", 1, 2, 0), ("msub", 1, 2, 9)],
     ("msub", 1, 3, 8), MAX, MAX),
    ("mul-FPR-cannot-set-history", [("adda", 1, 6, 0), ("mul", 1, 2, 9)],
     ("msub", 1, 3, 8), 0, MAX),
    ("add-FPR-cannot-set-history", [("adda", 1, 6, 0), ("add", 1, 2, 9)],
     ("msub", 1, 3, 8), 0, MAX),
    ("sub-FPR-cannot-set-history", [("adda", 1, 6, 0), ("sub", 1, 5, 9)],
     ("msub", 1, 3, 8), 0, MAX),
    ("madd-FPR-cannot-set-history", [("adda", 1, 6, 0), ("madd", 1, 2, 9)],
     ("msub", 1, 3, 8), 0, MAX),
    ("msub-FPR-cannot-set-history", [("adda", 1, 6, 0), ("msub", 1, 2, 9)],
     ("msub", 1, 3, 8), 0, MAX),
    ("madda-retains-history", [("mula", 1, 2, 0), ("madda", 3, 3, 0)],
     ("msub", 1, 3, 8), MAX, MAX),
    ("msuba-retains-history", [("mula", 1, 2, 0), ("msuba", 3, 3, 0)],
     ("msub", 1, 3, 8), MAX, MAX),
]


def literal(reg, value):
    return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]


def fpr(reg, value):
    return literal(9, value) + [(0x11 << 26) | (4 << 21) | (9 << 16) | (reg << 11), 0]


def operation(op, fs, ft, fd):
    return (0x11 << 26) | (16 << 21) | (ft << 16) | (fs << 11) | (fd << 6) | OP[op]


def store(reg, offset):
    return [(0x11 << 26) | (10 << 16) | (reg << 11), 0, ins(0x2B, 8, 10, offset)]


def fcr(seed):
    return literal(9, seed) + [(0x11 << 26) | (6 << 21) | (9 << 16) | (31 << 11), 0]


def fixture():
    observed = json.loads(OBSERVATIONS.read_text())["observations"]
    words = literal(8, MAILBOX)
    cases = []

    def finish(primary, offset):
        words.extend([operation("madd", 6, 7, 4), 0])
        words.extend(store(primary, offset) + store(4, offset + 4))
        words.extend([(0x11 << 26) | (2 << 21) | (10 << 16) | (31 << 11), 0,
                      ins(0x2B, 8, 10, offset + 8)])
        for reg, at in ((1, 12), (2, 16), (3, 20)):
            words.extend(store(reg, offset + at))

    def append_numeric(index, fd=3, alias=False):
        row = observed[index]
        offset = 0x40 + len(cases) * 32
        start = ENTRY + len(words) * 4
        words.extend(fpr(5, row["acc"]) + fpr(6, 0x80000000) + fpr(7, 0))
        words.extend([operation("adda", 5, 6, 0), 0])
        words.extend(fpr(1, row["fs"]) + fpr(2, row["ft"]) + fpr(3, 0x1337))
        words.extend(fcr(0))
        acc = row["op"] in ACC_WRITERS
        words.extend([operation(row["op"], 1, 2, 0 if acc else fd), 0])
        finish(4 if acc else fd, offset)
        cases.append({"name": f"{row['op']}-{index:03}-fd{fd}" + ("-alias" if alias else ""),
                      "kind": "published", "observation": index, "fd": fd, "seed": 0,
                      "offset": offset, "bytes_written": 24,
                      "start_pc": start, "end_pc": ENTRY + len(words) * 4})

    for index in range(len(observed)):
        append_numeric(index)
    for op in ("add", "sub", "madd", "msub"):
        index = next(i for i, row in enumerate(observed)
                     if row["op"] == op and row["fs"] == ONE and row["ft"] == ONE
                     and (op in ("add", "sub") or row["acc"] == ONE))
        for fd in (1, 2):
            append_numeric(index, fd, True)
    for seed in (0, 0x0083C078):
        for index, (name, steps, consumer, _, _) in enumerate(HISTORIES):
            offset = 0x40 + len(cases) * 32
            start = ENTRY + len(words) * 4
            for reg, value in ((1, MAX), (2, MAX), (3, ONE), (5, NEGMAX),
                               (6, 0x80000000), (7, 0), (9, 0x1337)):
                words.extend(fpr(reg, value))
            words.extend([operation("adda", 7, 6, 0), 0])
            for step in steps:
                words.extend([operation(*step), 0])
            # CTC1 overwrites FCR after establishing ACC history; history is independent.
            words.extend(fcr(seed))
            words.extend([operation(*consumer), 0])
            finish(8, offset)
            cases.append({"name": f"history-{name}-seed{seed:08x}",
                          "kind": "history", "history": index, "seed": seed,
                          "offset": offset, "bytes_written": 24,
                          "start_pc": start, "end_pc": ENTRY + len(words) * 4})
    words.extend(literal(9, DONE) + [ins(0x2B, 8, 9, 0), ins(4, 0, 0, -1), 0])
    if len(words) * 4 >= MAILBOX - ENTRY or len(cases) * 32 + 0x40 >= 0x8000:
        raise ValueError("Own arithmetic fixture overlaps code/mailbox or store range")
    length = 0x40 + len(cases) * 32 + 64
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


def expected_mailbox(frozen, layout):
    data = OBSERVATIONS.read_bytes()
    if hashlib.sha256(data).hexdigest() != frozen["observations_sha256"]:
        raise ValueError("Arithmetic observation identity differs")
    observed = json.loads(data)["observations"]
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<4I", result, 0, DONE, 1, len(layout["cases"]), layout["words"])
    # Numeric columns remain the published values. Status is a separately
    # authored original-model/manual contract, never a console observation.
    status_data = STATUS_CONTRACT.read_bytes()
    if hashlib.sha256(status_data).hexdigest() != frozen["status_contract_sha256"]:
        raise ValueError("Arithmetic status-contract identity differs")

    def unique_pairs(pairs):
        result = {}
        for name, value in pairs:
            if name in result:
                raise ValueError("Duplicate arithmetic status context/member")
            result[name] = value
        return result

    status = json.loads(status_data, object_pairs_hook=unique_pairs)
    contexts = {case["name"] for case in layout["cases"]}
    if (status["format"] != 1 or status["fixture_elf_sha256"] != frozen["elf_sha256"]
            or status["layout_canonical_sha256"] != frozen["layout_canonical_sha256"]
            or status["published_numeric_observations_sha256"] != frozen["observations_sha256"]
            or len(contexts) != len(layout["cases"])
            or set(status["statuses"]) != contexts):
        raise ValueError("Arithmetic status-contract contexts or fixture differ")
    own_status = {}
    for name, value in status["statuses"].items():
        if (not isinstance(value, str) or len(value) != 8
                or any(c not in "0123456789abcdef" for c in value)):
            raise ValueError("Invalid arithmetic status word")
        own_status[name] = int(value, 16)
    for case in layout["cases"]:
        if case["kind"] == "history":
            _, _, _, value, acc = HISTORIES[case["history"]]
            registers = [MAX, MAX, ONE]
        else:
            row = observed[case["observation"]]
            value, acc = row["expected"], row["observed_acc"]
            registers = [row["fs"], row["ft"], 0x1337]
            if row["op"] not in ACC_WRITERS:
                registers[case["fd"] - 1] = value
        struct.pack_into("<6I", result, case["offset"], value, acc,
                         own_status[case["name"]], *registers)
    return bytes(result)
