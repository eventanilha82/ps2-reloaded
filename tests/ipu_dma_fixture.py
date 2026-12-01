"""Original EE probe for the normal to-IPU DMA count and the empty chain control."""

import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf


DATA = 0x102000
MAILBOX = 0x103000
ROWS = (
    ("normal-zero", 0, 0x101),
    ("normal-one", 1, 0x101),
    ("chain-empty-end", 0, 0x105),
)
OBSERVATIONS = ("initial_data", "pending_busy", "data", "busy", "qwc", "madr", "str", "irq")


def fixture():
    code = []
    ipu, fifo, dma, data, mailbox, tmp, qword, loop, global_dma = range(8, 17)

    def literal(reg, value):
        code.extend((ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)))

    def store(base, offset, value):
        literal(tmp, value)
        code.append(ins(0x2B, base, tmp, offset))

    def observe(base, register, output, mask=None):
        code.append(ins(0x23, base, tmp, register))
        if mask is not None:
            code.append(ins(0x0C, tmp, tmp, mask))
        code.append(ins(0x2B, mailbox, tmp, output))

    def settle():
        code.extend((ins(0x09, 0, loop, 512), ins(0x09, loop, loop, -1), ins(0x05, loop, 0, -2), 0))

    for reg, address in ((ipu, 0x10002000), (fifo, 0x10007010), (dma, 0x1000B400),
                         (data, DATA), (mailbox, MAILBOX), (global_dma, 0x1000E000)):
        literal(reg, address)
    store(global_dma, 0, 1)
    cases = []
    for index, (name, count, chcr) in enumerate(ROWS):
        out = 0x40 + index * 0x30
        cases.append({"name": name, "offset": out, "bytes_written": 4 * len(OBSERVATIONS)})
        store(dma, 0, 1)  # Abort the unfinished transfer before the next row.
        store(global_dma, 0x10, 0x10)
        store(ipu, 0x10, 0x40000000)
        store(ipu, 0, 96)
        settle()
        code.extend((ins(0x1E, data, qword, 0), ins(0x1F, fifo, qword, 0)))
        store(ipu, 0, 0x40000000)
        settle()
        observe(ipu, 0, out)
        store(ipu, 0, 0x40000020)
        settle()
        observe(ipu, 4, out + 4)
        store(dma, 0x10, DATA + 0x10)
        store(dma, 0x20, count)
        store(dma, 0x30, DATA + 0x100)
        store(dma, 0, chcr)
        settle()
        observe(ipu, 0, out + 8)
        observe(ipu, 4, out + 12)
        observe(dma, 0x20, out + 16)
        observe(dma, 0x10, out + 20)
        observe(dma, 0, out + 24, 0x100)
        observe(global_dma, 0x10, out + 28, 0x10)
    store(mailbox, 0, DONE)
    code.extend((ins(0x04, 0, 0, -1), 0))

    length = 0x40 + len(ROWS) * 0x30
    size = MAILBOX - ENTRY + length
    elf = make_elf()[:0x100] + bytes(size)
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, size, size, 7, 16)
    assert 4 * len(code) < DATA - ENTRY
    struct.pack_into(f"<{len(code)}I", elf, 0x100, *code)
    at = 0x100 + DATA - ENTRY
    elf[at + 12:at + 16] = b"\x00\x00\x01\xb7"
    for index in range(8):
        struct.pack_into(">4I", elf, at + 0x10 + index * 16, 0x12345678 + index, 1, 2, 3)
    struct.pack_into("<4I", elf, at + 0x100, 0x70000000, 0, 0, 0)  # END, zero qwords.
    at = 0x100 + MAILBOX - ENTRY
    elf[at:at + length] = b"\xA5" * length
    struct.pack_into("<4I", elf, at, 0, 1, len(cases), len(code))
    return elf, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length, "done": DONE,
                 "words": len(code), "cases": cases}
