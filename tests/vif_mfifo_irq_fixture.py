"""Guest EE control for the Reloaded MFIFO-empty interrupt contract."""

import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf
from vif_mfifo_fixture import RING
from vif_tag_fixture import MAILBOX


def fixture():
    """Raise MFIFO empty on VIF1 and observe delivery through a guest DMAC handler."""
    code = [0x42000039]  # DI while installing the handler.
    dma, drain, producer, mailbox, value, count = range(8, 14)
    handler_offset = 0x800
    handler = ENTRY + handler_offset
    seen_count, seen_cause = 0x20, 0x24
    cases = []

    def immediate(reg, number):
        code.extend((ins(15, 0, reg, number >> 16), ins(13, reg, reg, number)))

    def store(reg, offset, number):
        immediate(value, number)
        code.append(ins(43, reg, value, offset))

    def empty_vif1():
        store(drain, 0x00, 0x05)
        store(drain, 0x20, 0)
        store(drain, 0x30, RING)
        store(producer, 0x10, RING)
        store(drain, 0x00, 0x145)

    def observe(name):
        offset = 0x40 + 0x10 * len(cases)
        cases.append({"name": name, "offset": offset, "fields": ["d_stat", "calls", "cause"]})
        code.extend((ins(9, 0, count, 4096), ins(9, count, count, -1), ins(5, count, 0, -2), 0))
        code.append(ins(35, dma, value, 0x10))
        immediate(count, 0x40004000)
        code.extend(((value << 21) | (count << 16) | (value << 11) | 0x24,
                     ins(43, mailbox, value, offset)))
        for index, source in enumerate((seen_count, seen_cause), 1):
            code.extend((ins(35, mailbox, value, source), ins(43, mailbox, value, offset + 4 * index)))

    for reg, address in ((dma, 0x1000E000), (drain, 0x10009000), (producer, 0x1000D000), (mailbox, MAILBOX)):
        immediate(reg, address)
    # A direct call makes the handler entry visible to the static translator.
    code.extend((0x0C000000 | (handler >> 2), ins(9, 0, 4, 0)))
    store(mailbox, seen_count, 0)
    store(mailbox, seen_cause, 0xFFFFFFFF)
    immediate(4, 14)
    immediate(5, handler)
    code.extend((ins(9, 0, 6, 0), ins(9, 0, 7, 0), ins(9, 0, 3, 0x12), 0x0000000C))  # AddDmacHandler.
    immediate(4, 14)
    code.extend((ins(9, 0, 3, 0x17), 0x0000000C))  # DisableDmac.
    store(dma, 0x10, 0x4000)
    store(dma, 0x40, 0x70)
    store(dma, 0x50, RING)
    store(dma, 0x00, 0x09)
    code.append(0x42000038)  # EI.
    empty_vif1()
    observe("raised-while-masked")
    store(dma, 0x10, 0x40000000)
    observe("unmasked-pending")
    observe("no-repeat-after-ack")
    empty_vif1()
    observe("raised-while-unmasked")
    store(dma, 0x10, 0x40000000)
    empty_vif1()
    observe("raised-after-remask")
    store(dma, 0x10, 0x40004000)  # Acknowledge latched status while toggling the mask on.
    observe("cleared-before-unmask")
    store(mailbox, 0, DONE)
    code.extend((ins(4, 0, 0, -1), 0))

    handler_code = (ins(15, 0, 14, MAILBOX >> 16), ins(13, 14, 14, MAILBOX),
                    ins(35, 14, 15, seen_count), ins(9, 15, 15, 1), ins(43, 14, 15, seen_count),
                    ins(43, 14, 4, seen_cause), ins(9, 0, 2, 0), (31 << 21) | 0x08, 0)
    assert 4 * len(code) <= handler_offset
    length = 0x40 + 0x10 * len(cases)
    size = MAILBOX - ENTRY + length
    elf = make_elf()[:0x100] + bytes(size)
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, size, size, 7, 16)
    struct.pack_into(f"<{len(code)}I", elf, 0x100, *code)
    struct.pack_into(f"<{len(handler_code)}I", elf, 0x100 + handler_offset, *handler_code)
    start = 0x100 + MAILBOX - ENTRY
    elf[start:] = bytes((0xA5,)) * length
    words = len(code) + len(handler_code)
    struct.pack_into("<4I", elf, start, 0, 1, len(cases), words)
    return elf, {"bytes": length, "mailbox": MAILBOX, "done": DONE, "words": words, "cases": cases}
