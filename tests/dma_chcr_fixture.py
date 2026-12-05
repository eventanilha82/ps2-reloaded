"""Observe EE DMA control writes while each IPU channel is active and stopped."""

import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf


DATA = 0x102000
CHAIN = DATA + 0x200
MAILBOX = 0x103000
FIELDS = ("chcr", "qwc", "madr", "completion")


def fixture():
    code, cases = [], []
    ipu, dma3, dma4, dmac, mailbox, tmp, loop = range(8, 15)

    def literal(reg, value):
        code.extend((ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)))

    def store(base, offset, value):
        literal(tmp, value)
        code.append(ins(0x2B, base, tmp, offset))

    def settle():
        code.extend((ins(0x09, 0, loop, 512), ins(0x09, loop, loop, -1), ins(0x05, loop, 0, -2), 0))

    def sample(name, channel):
        offset = 0x40 + len(cases) * 0x20
        for index, address in enumerate((0, 0x20, 0x10)):
            code.extend((ins(0x23, channel, tmp, address), ins(0x2B, mailbox, tmp, offset + index * 4)))
        mask = 0x08 if channel == dma3 else 0x10
        code.extend((ins(0x23, dmac, tmp, 0x10), ins(0x0C, tmp, tmp, mask),
                     ins(0x2B, mailbox, tmp, offset + 12)))
        cases.append({"name": name, "offset": offset, "bytes_written": 4 * len(FIELDS), "fields": list(FIELDS)})

    def change(name, channel, value):
        store(channel, 0, value)
        settle()
        sample(name, channel)

    for reg, address in ((ipu, 0x10002000), (dma3, 0x1000B000), (dma4, 0x1000B400),
                         (dmac, 0x1000E000), (mailbox, MAILBOX)):
        literal(reg, address)
    store(dmac, 0, 1)
    store(dmac, 0x10, 0x18)
    store(ipu, 0x10, 0x40000000)
    store(ipu, 0, 0)
    settle()

    # The output channel waits for decoded qwords. The input channel later
    # waits for space after filling the eight external FIFO slots.
    store(dma3, 0x10, DATA + 0x100)
    store(dma3, 0x20, 2)
    change("output-started", dma3, 0x5A5A0100)
    change("output-write-with-str-set", dma3, 0xCAFE01C5)
    change("output-stop", dma3, 0x000000C5)
    change("output-idle-reconfigure", dma3, 0)

    store(dma4, 0x10, DATA)
    store(dma4, 0x20, 12)
    change("input-normal-started", dma4, 0x003C0101)
    change("input-normal-write-with-str-set", dma4, 0xA5AA0184)
    change("input-normal-stop", dma4, 0)
    store(ipu, 0, 0)
    settle()
    sample("input-normal-stop-with-fifo-space", dma4)
    change("input-normal-idle-reconfigure", dma4, 0x008400C5)
    store(dma4, 0x10, DATA)
    store(dma4, 0x20, 1)
    change("input-normal-restart-completes", dma4, 0x101)

    store(dmac, 0x10, 0x10)
    store(ipu, 0, 0)
    settle()
    store(dma4, 0x20, 0)
    store(dma4, 0x30, CHAIN)
    change("input-chain-tag-latched", dma4, 0x105)
    change("input-chain-write-with-str-set", dma4, 0x111101C1)
    change("input-chain-stop", dma4, 0x222200C1)
    change("input-chain-idle-reconfigure", dma4, 0)

    store(mailbox, 0, DONE)
    code.extend((ins(0x04, 0, 0, -1), 0))
    length = 0x40 + len(cases) * 0x20
    size = MAILBOX - ENTRY + length
    elf = make_elf()[:0x100] + bytes(size)
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, size, size, 7, 16)
    assert 4 * len(code) < DATA - ENTRY
    struct.pack_into(f"<{len(code)}I", elf, 0x100, *code)
    for start in (DATA, CHAIN + 16):
        for index in range(12):
            struct.pack_into(">4I", elf, 0x100 + start - ENTRY + index * 16, index, 1, 2, 3)
    struct.pack_into("<4I", elf, 0x100 + CHAIN - ENTRY, 0x7000000C, 0, 0, 0)  # END, 12 qwords.
    at = 0x100 + MAILBOX - ENTRY
    elf[at:at + length] = b"\xA5" * length
    struct.pack_into("<4I", elf, at, 0, 1, len(cases), len(code))
    return elf, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length, "done": DONE,
                 "words": len(code), "cases": cases}
