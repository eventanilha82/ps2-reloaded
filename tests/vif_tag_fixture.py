"""Own EE fixture for transfers spanning two VIF source-chain tags."""

import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf


TAGS = 0x104000
MAILBOX = 0x108000
STCYCL = 0x01000101
UNPACK = 0x6C010000
MARK = 0x07005678
A, B, C, D = 0x00112233, 0x00445566, 0x00778899, 0x00AABBCC
FIELDS = ("cycle", "mark", "num", "str", "completion_irq", "vu_x", "vu_y", "vu_z", "vu_w")


def tags(head, first, tail, last, irq=False):
    cnt = 0x10000000 | (0x80000000 if irq else 0) | (len(first) // 4)
    end = 0x70000000 | (len(last) // 4)
    return (cnt, 0, *head, *first, end, 0, *tail, *last)


def fixture():
    # The first three streams split one V4_32 at different positions.
    # A zero-QWC END still carries tag data when TTE is set.
    streams = (
        ("split-before-x", 0x145, tags((STCYCL, 0), (0, 0, 0, UNPACK), (A, B), (C, D, MARK, 0))),
        ("split-after-x", 0x145, tags((STCYCL, 0), (0, 0, UNPACK, A), (B, C), (D, MARK, 0, 0))),
        ("empty-end", 0x145, tags((STCYCL, 0), (0, UNPACK, A, B), (C, D), ())),
        ("tte-disabled", 0x105, tags((MARK, 0), (STCYCL, 0, 0, UNPACK), (MARK, 0), (A, B, C, D))),
        ("tag-irq-disabled", 0x145, tags((STCYCL, UNPACK), (A, B, C, D), (MARK, 0), (), irq=True)),
        ("tag-irq-enabled", 0x1C5, tags((STCYCL, UNPACK), (A, B, C, D), (MARK, 0), (), irq=True)),
    )
    return _build(streams, 1)


def packed_fixture():
    """Use identical unmasked VIF words with the payload in one or two tags."""
    formats = (
        ("v4-16-signed", STCYCL, 0x6D010000, 0x99998888, 0xBBBBAAAA),
        ("v4-16-unsigned", STCYCL, 0x6D014000, 0x99998888, 0xBBBBAAAA),
        ("v4-8-signed", STCYCL, 0x6E020000, 0xBBAA9988, 0x7F8001FF),
        ("v4-8-unsigned-skip", 0x01000102, 0x6E024000, 0xBBAA9988, 0x7F8001FF),
        ("v4-5-four", STCYCL, 0x6F040000, 0x801FFFFF, 0x001F03E0),
        ("v4-5-three-skip", 0x01000102, 0x6F030000, 0x801FFFFF, 0xFC0003E0),
    )
    streams = []
    for name, cycle, unpack, first, last in formats:
        contiguous = tags((cycle, 0), (), (0, 0), (unpack, first, last, MARK))
        split = tags((cycle, 0), (0, 0, unpack, first), (last, MARK), ())
        streams.extend(((name + "-contiguous", 0x145, contiguous), (name + "-split", 0x145, split)))
    return _build(streams, 5)


def _build(streams, vectors):
    fields = FIELDS
    if vectors != 1:
        fields = FIELDS[:5] + tuple(f"vu_{vector}_{lane}" for vector in range(vectors) for lane in "xyzw")
    stride = (len(fields) * 4 + 15) & ~15
    code, cases, packets = [], [], []
    vif, dma, vu, global_dma, mailbox, tmp, loop = range(8, 15)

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

    literal(global_dma, 0x1000E000)
    literal(mailbox, MAILBOX)
    store(global_dma, 0, 1)
    for unit in (0, 1):
        literal(vif, 0x10003800 + unit * 0x400)
        literal(dma, 0x10008000 + unit * 0x1000)
        literal(vu, 0x11004000 + unit * 0x8000)
        for name, chcr, packet in streams:
            out = 0x40 + len(cases) * stride
            tag = TAGS + len(cases) * 0x40
            cases.append({"name": f"vif{unit}-{name}", "offset": out, "fields": list(fields),
                          "bytes_written": 4 * len(fields)})
            packets.append((tag, packet))
            store(dma, 0, 1)
            store(global_dma, 0x10, 1 << unit)
            store(vif, 0x10, 1)
            store(vif, 0x30, 0x1234)
            for lane in range(4 * vectors):
                store(vu, lane * 4, 0xDEADC0DE)
            store(dma, 0x10, 0)
            store(dma, 0x20, 0)
            store(dma, 0x30, tag)
            store(dma, 0, chcr)
            # Allow the reference core's DMA event to settle before reading.
            code.extend((ins(9, 0, loop, 512), ins(9, loop, loop, -1), ins(5, loop, 0, -2), 0))
            observe(vif, 0x40, out)
            observe(vif, 0x30, out + 4)
            observe(vif, 0x60, out + 8)
            observe(dma, 0, out + 12, 0x100)
            observe(global_dma, 0x10, out + 16, 1 << unit)
            for lane in range(4 * vectors):
                observe(vu, lane * 4, out + 20 + lane * 4)

    store(mailbox, 0, DONE)
    code.extend((ins(4, 0, 0, -1), 0))
    length = 0x40 + len(cases) * stride + 0x40
    size = MAILBOX - ENTRY + length
    elf = make_elf()[:0x100] + bytes(size)
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, size, size, 7, 16)
    assert len(code) * 4 < TAGS - ENTRY and TAGS + len(cases) * 0x40 <= MAILBOX
    struct.pack_into(f"<{len(code)}I", elf, 0x100, *code)
    for address, packet in packets:
        assert len(packet) % 4 == 0 and len(packet) * 4 <= 0x40
        struct.pack_into(f"<{len(packet)}I", elf, 0x100 + address - ENTRY, *packet)
    at = 0x100 + MAILBOX - ENTRY
    elf[at:at + length] = b"\xA5" * length
    struct.pack_into("<4I", elf, at, 0, 1, len(cases), len(code))
    return elf, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length, "done": DONE,
                 "words": len(code), "cases": cases}
