"""Own EE DMA observations for reserved VIF commands and the ME1 mask."""

import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf

PACKETS = 0x105000
MAILBOX = 0x108000
MARK_OLD = 0x1234
MARK_NEW = 0x5678
CANARY = 0xCCCCCCCC
ER1 = 0x2000
RESERVED = (0x08000000, 0x63010000, 0x67010000, 0x6B010000, 0x73010000, 0x77010000, 0x7B010000)
VIF1_ONLY = (0x02000012, 0x03000034, 0x06008000, 0x11000000, 0x13000000, 0x50000001, 0x51000001)
PACKED = (0x6F010000, 0x7F010000)
FIELDS = ('er1', 'mark', 'x', 'y', 'z', 'w')


def fixture():
    code, cases, packets = [], [], []
    vif, dma, vu, master, mailbox, value, loop = range(8, 15)

    def immediate(reg, number):
        code.extend((ins(15, 0, reg, number >> 16), ins(13, reg, reg, number)))

    def store(reg, offset, number):
        immediate(value, number)
        code.append(ins(43, reg, value, offset))

    def start(unit, packet, mask_error):
        assert packet and len(packet) % 4 == 0
        store(dma, 0, 1)
        store(master, 0x10, 1 << unit)
        store(vif, 0x10, 1)
        store(vif, 0x20, 6 if mask_error else 2)
        store(vif, 0x30, MARK_OLD)
        for lane in range(4):
            store(vu, lane * 4, CANARY)
        store(dma, 0x10, PACKETS + len(packets) * 4)
        packets.extend(packet)
        store(dma, 0x20, len(packet) // 4)
        store(dma, 0, 0x101)

    def observe(unit, command, phase):
        # Settle before testing register/data semantics, independent of DMA latency.
        code.extend((ins(9, 0, loop, 512), ins(9, loop, loop, -1), ins(5, loop, 0, -2), 0))
        at = 0x40 + len(cases) * 0x20
        cases.append({'name': f'vif{unit}-{command >> 24:02x}-{phase}', 'offset': at,
                      'fields': list(FIELDS), 'bytes_written': 4 * len(FIELDS)})
        code.extend((ins(35, vif, value, 0), ins(12, value, value, ER1), ins(43, mailbox, value, at),
                     ins(35, vif, value, 0x30), ins(43, mailbox, value, at + 4)))
        for lane in range(4):
            code.extend((ins(35, vu, value, lane * 4), ins(43, mailbox, value, at + 8 + lane * 4)))

    immediate(master, 0x1000E000)
    immediate(mailbox, MAILBOX)
    store(master, 0, 1)
    cycle = 0x01000101
    mark = 0x07000000 | MARK_NEW
    for unit in (0, 1):
        immediate(vif, 0x10003800 + 0x400 * unit)
        immediate(dma, 0x10008000 + 0x1000 * unit)
        immediate(vu, 0x11004000 + 0x8000 * unit)
        reserved = RESERVED if unit else RESERVED + VIF1_ONLY
        for command in reserved:
            packet = (cycle, command, mark, 0)
            start(unit, packet, mask_error=False)
            observe(unit, command, 'stalled')
            store(vif, 0x10, 8)
            observe(unit, command, 'released')
            start(unit, packet, mask_error=True)
            observe(unit, command, 'masked')
        for command in PACKED:
            start(unit, (cycle, command, 0xD245, mark), mask_error=False)
            observe(unit, command, 'packed')
        if unit:
            for command in VIF1_ONLY:
                if command >> 24 in (0x50, 0x51):
                    # One aligned GIFtag with an empty packet and end-of-packet set.
                    packet = (cycle, 0, 0, command, 0x8000, 0, 0, 0, mark, 0, 0, 0)
                else:
                    # Release PATH3 before leaving its positive masking control.
                    tail = 0x06000000 if command == 0x06008000 else 0
                    packet = (cycle, command, tail, mark)
                start(unit, packet, mask_error=False)
                observe(unit, command, 'vif1-valid')

    store(mailbox, 0, DONE)
    code.extend((ins(4, 0, 0, -1), 0))
    length = 0x40 + len(cases) * 0x20 + 0x40
    size = MAILBOX - ENTRY + length
    elf = make_elf()[:0x100] + bytes(size)
    struct.pack_into('<8I', elf, 52, 1, 0x100, ENTRY, ENTRY, size, size, 7, 16)
    assert len(code) * 4 < PACKETS - ENTRY and len(packets) * 4 < MAILBOX - PACKETS
    for address, words in ((ENTRY, code), (PACKETS, packets)):
        struct.pack_into(f'<{len(words)}I', elf, 0x100 + address - ENTRY, *words)
    start = 0x100 + MAILBOX - ENTRY
    elf[start:] = b'\xA5' * length
    struct.pack_into('<5I', elf, start, 0, 1, len(cases), len(code), 0)
    return elf, {'entry': ENTRY, 'mailbox': MAILBOX, 'bytes': length, 'done': DONE,
                 'words': len(code), 'cases': cases}


def expected_mailbox(frozen, layout):
    observations = frozen['observations']
    if set(observations) != {case['name'] for case in layout['cases']}:
        raise ValueError('VIF error observation identities differ')
    result = bytearray(b'\xA5' * layout['bytes'])
    struct.pack_into('<5I', result, 0, layout['done'], 1, len(layout['cases']), layout['words'], 0)
    for case in layout['cases']:
        words = observations[case['name']]
        if len(words) * 4 != case['bytes_written']:
            raise ValueError('VIF error observation length differs')
        struct.pack_into(f'<{len(words)}I', result, case['offset'], *words)
    return bytes(result)
