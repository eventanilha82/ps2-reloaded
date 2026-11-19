"""Own finite EE driver for the six published CPCOND0 states and BC0 slots."""
import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf

MAILBOX = 0x200000
PAYLOAD = 0x110000
BRANCHES = (("BC0F", 0), ("BC0T", 1), ("BC0FL", 2), ("BC0TL", 3))


def fixture():
    words, cases, labels, fixups = [], [], {}, []

    def emit(*values):
        words.extend(values)

    def literal(reg, value):
        emit(ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value))

    def branch(op, rs, rt, label):
        fixups.append((len(words), op, rs, rt, label))
        emit(0)

    def sample(name, group, branch_rt=None):
        start = ENTRY + 4 * len(words)
        offset = 0x40 + 16 * len(cases)
        if branch_rt is None:
            # Both paths execute a delay slot, as in the published observation.
            emit(0x0F, 0x40F)  # SYNC.L / SYNC.P
            branch(0x10, 8, 1, name + "-done")
            emit(ins(9, 0, 11, 1))
            branch(4, 0, 0, name + "-done")
            emit(ins(9, 0, 11, 0))
        else:
            emit(ins(9, 0, 11, 0))
            branch(0x10, 8, branch_rt, name + "-taken")
            emit(ins(9, 11, 11, 1), ins(9, 11, 11, 2))
            branch(4, 0, 0, name + "-done")
            emit(0)
            labels[name + "-taken"] = len(words)
            emit(ins(9, 11, 11, 4))
        labels[name + "-done"] = len(words)
        emit(ins(0x2B, 16, 11, offset), ins(0x23, 17, 12, 0x20),
             ins(0x2B, 16, 12, offset + 4), ins(0x23, 17, 12, 0x10),
             ins(0x0C, 12, 12, 0x200), ins(0x2B, 16, 12, offset + 8))
        cases.append({"name": name, "group": group, "offset": offset,
                      "bytes_written": 12, "start_pc": start,
                      "end_pc": ENTRY + 4 * len(words)})

    literal(16, MAILBOX)
    literal(17, 0x1000E000)  # D_CTRL / D_STAT / D_PCR
    literal(18, 0x1000D400)  # D9: toSPR
    emit(ins(9, 0, 10, 0x200), ins(0x2B, 17, 10, 0x10),
         ins(0x2B, 17, 0, 0x20))  # Own controlled initial state.
    sample("initial", "published")
    emit(ins(0x2B, 17, 10, 0x20))
    sample("select-channel9", "published")

    # Populate all 16 KiB through the uncached alias before normal DMA.
    literal(8, PAYLOAD)
    literal(9, PAYLOAD | 0x20000000)
    emit(ins(9, 0, 13, 4096))
    labels["copy"] = len(words)
    emit(ins(0x23, 8, 12, 0), ins(0x2B, 9, 12, 0), ins(9, 8, 8, 4),
         ins(9, 9, 9, 4), ins(9, 13, 13, -1))
    branch(5, 13, 0, "copy")
    emit(0)
    literal(8, PAYLOAD)
    emit(ins(0x2B, 18, 0, 0), ins(0x2B, 18, 8, 0x10),
         ins(0x2B, 18, 0, 0x30), ins(0x2B, 18, 0, 0x80),
         ins(9, 0, 12, 1024), ins(0x2B, 18, 12, 0x20),
         ins(9, 0, 12, 1), ins(0x2B, 17, 12, 0),
         ins(9, 0, 12, 0x101), ins(0x2B, 18, 12, 0), ins(9, 0, 13, 30000))
    labels["wait"] = len(words)
    emit(ins(0x23, 18, 12, 0), ins(0x0C, 12, 12, 0x100))
    branch(4, 12, 0, "sent")
    emit(0, ins(9, 13, 13, -1))
    branch(5, 13, 0, "wait")
    emit(0)
    labels["sent"] = len(words)
    emit(ins(0x2B, 16, 12, 0x10))  # Timeout/STR guard is compared, not ignored.
    sample("after-dma", "published")
    emit(ins(0x2B, 17, 0, 0x20))
    sample("clear-selection", "published")
    emit(ins(0x2B, 17, 10, 0x20))
    sample("restore-selection", "published")
    emit(ins(0x2B, 17, 10, 0x10))
    sample("ack-channel9", "published")
    for condition in (False, True):
        if condition:
            emit(ins(0x2B, 17, 0, 0x20))
        for name, rt in BRANCHES:
            sample(f"{name}-{'true' if condition else 'false'}", "branch-contract", rt)
    literal(9, DONE)
    emit(ins(0x2B, 16, 9, 0))
    labels["idle"] = len(words)
    branch(4, 0, 0, "idle")
    emit(0)
    for at, op, rs, rt, label in fixups:
        distance = labels[label] - at - 1
        assert -32768 <= distance < 32768
        words[at] = ins(op, rs, rt, distance)
    assert len(words) * 4 < PAYLOAD - ENTRY
    length = 0x40 + 16 * len(cases) + 64
    elf = make_elf()
    image_size = MAILBOX - ENTRY + length
    elf.extend(bytes(0x100 + image_size - len(elf)))
    elf[0x100:] = bytes(image_size)
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, image_size, image_size, 7, 16)
    struct.pack_into(f"<{len(words)}I", elf, 0x100, *words)
    # Own deterministic data; the branch expectations do not model DMA output.
    for index in range(4096):
        struct.pack_into("<I", elf, 0x100 + PAYLOAD - ENTRY + index * 4,
                         (0x12345678 + index * 0x01010101) & 0xFFFFFFFF)
    at = 0x100 + MAILBOX - ENTRY
    elf[at:at + length] = b"\xA5" * length
    struct.pack_into("<4I", elf, at, 0, 1, len(cases), len(words))
    return elf, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length, "done": DONE,
                 "words": len(words), "cases": cases, "tail_guard_bytes": 64,
                 "own_initial_state": "PCR=0 and channel9 CIS acknowledged",
                 "DMA": {"channel": 9, "qwords": 1024, "poll_budget": 30000}}
