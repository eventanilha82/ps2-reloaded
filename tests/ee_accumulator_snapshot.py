"""Own two-phase EE program for complete-machine ACC snapshot continuity."""
import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf

MAILBOX = 0x102000


def fixture():
    words = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def fpr(reg, value):
        return literal(9, value) + [(0x11 << 26) | (4 << 21) | (9 << 16) | (reg << 11), 0]

    def operation(function, fs, ft, fd):
        return (0x11 << 26) | (16 << 21) | (ft << 16) | (fs << 11) | (fd << 6) | function

    def store(reg, offset):
        return [(0x11 << 26) | (10 << 16) | (reg << 11), 0, ins(0x2B, 8, 10, offset)]

    words.extend(literal(8, MAILBOX))
    for reg, value in ((1, 0x7FFFFFFF), (2, 0x7FFFFFFF), (3, 0x3F800000),
                       (6, 0x80000000), (7, 0)):
        words.extend(fpr(reg, value))
    words.extend([operation(0x1A, 1, 2, 0), 0])  # Actual MULA establishes hidden overflow.
    words.extend(literal(9, 1) + [ins(0x2B, 8, 9, 0)])
    # The own program waits until its explicit RAM gate changes.
    words.extend([ins(0x23, 8, 10, 4), ins(4, 10, 0, -2), 0])
    words.extend([(0x11 << 26) | (6 << 21) | (31 << 11), 0])  # CTC1 zero,FCR31.
    words.extend([operation(0x1D, 1, 3, 4), 0, operation(0x1C, 6, 7, 5), 0])
    words.extend(store(4, 8) + store(5, 12))
    words.extend([(0x11 << 26) | (2 << 21) | (10 << 16) | (31 << 11), 0,
                  ins(0x2B, 8, 10, 16)])
    words.extend(literal(9, DONE) + [ins(0x2B, 8, 9, 0), ins(4, 0, 0, -1), 0])
    assert len(words) * 4 < MAILBOX - ENTRY
    initial = bytearray(b"\xA5" * 64)
    struct.pack_into("<2I", initial, 0, 0, 0)
    size = MAILBOX - ENTRY + len(initial)
    elf = make_elf()
    elf.extend(bytes(0x100 + size - len(elf)))
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, size,
                     (size + 0xFFF) & ~0xFFF, 7, 16)
    struct.pack_into(f"<{len(words)}I", elf, 0x100, *words)
    elf[0x100 + MAILBOX - ENTRY:] = initial
    return elf, {
        "entry": ENTRY, "words": len(words), "mailbox": MAILBOX, "bytes": len(initial),
        "gate_offset": 4, "result_offset": 8, "done": DONE,
        "snapshot_format": 24, "CPU_bytes": 1440,
        "active_ACC_offset": 20 + 688, "active_ACC_history_offset": 20 + 696,
        "active_FCR_offset": 20 + 692,
        "RAM_state_offset": 20 + 1440, "waiting_phase": 1,
        "overflow_result": 0x7FFFFFFF, "cleared_history_result": 0,
        "own_FCR_after_overflow_history": 0x01008011,
        "own_FCR_after_cleared_history": 0x01000001,
    }
