"""Owned VIF1 MFIFO payload with a producer gap across ring wrap."""

import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf
from vif_tag_fixture import MAILBOX, MARK, STCYCL


RING = 0x0010C000
REFERENCED_DATA = RING + 0x100
FIRST_VECTOR = (0x11223344, 0x55667788, 0x12345678, 0x23456789)
SECOND_VECTOR = (0x778899AA, 0x789ABCDE, 0xABCDEF01, 0xDEF01234)
UNPRODUCED = (0xBAD10001, 0xBAD10002, 0xBAD10003, 0xBAD10004)
DESTINATION_CANARY = 0xDEADC0DE
PAUSE_MARK = 0x4D463157
FIELDS = ("str", "madr", "qwc", "tadr", "producer", "irq", "vps", "num", "mark",
          "vu_0_x", "vu_0_y", "vu_0_z", "vu_0_w", "vu_1_x", "vu_1_y", "vu_1_z", "vu_1_w")


def fixture(wait_vblanks=0, *, indirect=False):
    code = [0x42000039]  # DI. DMA completion and empty flags are polled as registers.
    dma, drain, producer, vif, vu, ring, scratch, mailbox, value, count, intc = range(8, 19)

    def immediate(reg, number):
        code.extend((ins(15, 0, reg, number >> 16), ins(13, reg, reg, number)))

    def store(reg, offset, number):
        immediate(value, number)
        code.append(ins(43, reg, value, offset))

    def put(reg, start, words):
        for index, word in enumerate(words):
            store(reg, start + index * 4, word)

    def settle():
        code.extend((ins(9, 0, count, 512), ins(9, count, count, -1), ins(5, count, 0, -2), 0))

    def hold_for_snapshot():
        immediate(intc, 0x1000F000)
        store(mailbox, 0, PAUSE_MARK)
        store(intc, 0, 4)
        immediate(count, wait_vblanks)
        code.extend((ins(35, intc, value, 0), ins(12, value, value, 4), ins(4, value, 0, -3), 0,
                     ins(43, intc, value, 0), ins(9, count, count, -1), ins(5, count, 0, -7), 0))

    def produce(qwc, produced):
        store(producer, 0x10, RING + ((0x60 + produced * 16) & 0x7F))
        store(producer, 0x20, qwc)
        store(producer, 0x80, produced * 16)
        store(producer, 0x00, 0x100)
        settle()

    cases = []

    def observe_phase(name):
        output = 0x40 + len(cases) * 0x50
        cases.append({"name": name, "offset": output, "fields": list(FIELDS)})
        registers = [(drain, 0x00, 0x100), (drain, 0x10, None), (drain, 0x20, None), (drain, 0x30, None),
                     (producer, 0x10, None), (dma, 0x10, 0x4102), (vif, 0x00, 3), (vif, 0x60, None), (vif, 0x30, None)]
        registers.extend((vu, index * 4, None) for index in range(8))
        for index, (base, offset, mask) in enumerate(registers):
            code.append(ins(35, base, value, offset))
            if mask is not None:
                code.append(ins(12, value, value, mask))
            code.append(ins(43, mailbox, value, output + 4 * index))

    for register, address in ((dma, 0x1000E000), (drain, 0x10009000), (producer, 0x1000D000),
                              (vif, 0x10003C00), (vu, 0x1100C000), (ring, RING | 0x20000000),
                              (scratch, 0x70000000), (mailbox, MAILBOX)):
        immediate(register, address)
    if indirect:
        streams = tuple((f"{label}-{delivery}", tag, packets)
                        for label, tag in (("ref", 3), ("refs", 4), ("refe", 0))
                        for delivery, packets in (("staged", (1, 2)), ("contiguous", (3,))))
    else:
        streams = (("cnt-staged", 1, (2, 2)), ("cnt-contiguous", 1, (4,)),
                   ("end-staged", 7, (1, 1, 1)), ("end-contiguous", 7, (3,)),
                   ("cnt-tag-wait", 1, (0, 2, 2)))
    for name, tag, (first, *remaining) in streams:
        store(dma, 0x00, 0x01)
        store(drain, 0x00, 0x01)
        store(producer, 0x00, 0)
        store(vif, 0x10, 1)
        store(vif, 0x30, 0x1234)
        put(vu, 0, (DESTINATION_CANARY,) * 8)
        put(ring, 0, UNPRODUCED)
        put(ring, 0x10, (0x70000000, 0, 0, 0))
        if indirect:
            put(ring, REFERENCED_DATA - RING, (*FIRST_VECTOR, *SECOND_VECTOR))
            # A dummy CNT and an END follow the indirect tag in the ring.
            put(scratch, 0, ((tag << 28) | 2, REFERENCED_DATA, STCYCL, 0x6C020000,
                             0x10000000, 0, 0, 0, 0x70000000, 0, MARK, 0))
        else:
            put(scratch, 0, ((tag << 28) | 2, 0, STCYCL, 0x6C020000, *FIRST_VECTOR,
                             *SECOND_VECTOR, 0x70000000, 0, MARK, 0))
        store(dma, 0x40, 0x70)
        store(dma, 0x50, RING)
        store(dma, 0x00, 0x09)
        if first:
            produce(first, 0)
        else:
            store(producer, 0x10, RING + 0x60)
        store(dma, 0x10, 0x4102)
        store(drain, 0x10, 0)
        store(drain, 0x20, 0)
        store(drain, 0x30, RING + 0x60)
        store(drain, 0x00, 0x145)
        settle()
        observe_phase(f"{name}-part-1")
        if wait_vblanks and name in ("cnt-staged", "ref-staged"):
            hold_for_snapshot()
        produced = first
        for part, qwc in enumerate(remaining, 2):
            produce(qwc, produced)
            produced += qwc
            observe_phase(f"{name}-part-{part}")
    store(mailbox, 0, DONE)
    code.extend((ins(4, 0, 0, -1), 0))

    length = 0x40 + len(cases) * 0x50
    size = MAILBOX - ENTRY + length
    elf = make_elf()[:0x100] + bytes(size)
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, size, size, 7, 16)
    struct.pack_into(f"<{len(code)}I", elf, 0x100, *code)
    start = 0x100 + MAILBOX - ENTRY
    elf[start:] = b"\xA5" * length
    struct.pack_into("<4I", elf, start, 0, 1, len(cases), len(code))
    return elf, {"bytes": length, "mailbox": MAILBOX, "done": DONE, "words": len(code), "cases": cases}


def indirect_fixture():
    return fixture(indirect=True)
