"""Own EE control for VIF FBRST.STP and STC across an UNPACK boundary."""

import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf

PACKETS = 0x104000
MAILBOX = 0x108000
MARK_OLD = 0x1234
MARK_NEW = 0x5678
CANARY = 0xCCCCCCCC
FIRST = (0x12345678, 0x9ABCDEF0, 0xA7706152, 0xC130ABCD)
SECOND = (0x01020304, 0x80706050, 0x11337799, 0x2468ACE0)
FIELDS = ('vss', 'mark', *(f'vu{vector}_{lane}' for vector in range(2) for lane in 'xyzw'))


def fixture():
    code, cases = [], []
    vif, dma, vu, master, mailbox, value, loop = range(8, 15)
    mark_packet = (0x07000000 | MARK_NEW, 0, 0, 0)
    prefix = (0x01000101, 0, 0, 0x6C020000, *FIRST)
    suffix = (*SECOND, *mark_packet)

    def immediate(reg, number):
        code.extend((ins(15, 0, reg, number >> 16), ins(13, reg, reg, number)))

    def store(reg, offset, number):
        immediate(value, number)
        code.append(ins(43, reg, value, offset))

    def transfer(packet_offset, qwords):
        store(dma, 0x10, PACKETS + packet_offset)
        store(dma, 0x20, qwords)
        store(dma, 0, 0x101)

    def settle():
        # Fixed wait allows the software reference's DMA event to run.
        code.extend((ins(9, 0, loop, 512), ins(9, loop, loop, -1), ins(5, loop, 0, -2), 0))

    def reset(unit):
        store(dma, 0, 1)
        store(master, 0x10, 1 << unit)
        store(vif, 0x10, 1)
        store(vif, 0x30, MARK_OLD)
        for word in range(8):
            store(vu, word * 4, CANARY)

    def observe(unit, name, *, data_complete=False):
        settle()
        at = 0x40 + len(cases) * 0x30
        fields = FIELDS if data_complete else FIELDS[:2]
        cases.append({'name': f'vif{unit}-{name}', 'offset': at, 'fields': list(fields),
                      'bytes_written': 4 * len(fields)})
        # VSS is the documented software-stop bit. FIFO occupancy and VPS
        # timing belong to a separate test. No source words are normalized.
        code.extend((ins(35, vif, value, 0), ins(12, value, value, 0x100), ins(43, mailbox, value, at),
                     ins(35, vif, value, 0x30), ins(43, mailbox, value, at + 4)))
        if data_complete:
            for word in range(8):
                code.extend((ins(35, vu, value, word * 4), ins(43, mailbox, value, at + 8 + word * 4)))

    immediate(master, 0x1000E000)
    immediate(mailbox, MAILBOX)
    store(master, 0, 1)
    for unit in (0, 1):
        immediate(vif, 0x10003800 + 0x400 * unit)
        immediate(dma, 0x10008000 + 0x1000 * unit)
        immediate(vu, 0x11004000 + 0x8000 * unit)

        reset(unit)
        store(vif, 0x10, 4)
        observe(unit, 'stop-at-idle')
        transfer(0, 1)
        observe(unit, 'queued-at-idle-stop')
        store(vif, 0x10, 8)
        observe(unit, 'released-idle-stop')

        reset(unit)
        transfer(0x10, 2)
        settle()
        store(vif, 0x10, 4)
        observe(unit, 'requested-during-unpack')
        transfer(0x30, 2)
        observe(unit, 'completed-unpack-stops-before-mark', data_complete=True)
        store(vif, 0x10, 8)
        observe(unit, 'released-after-unpack', data_complete=True)

        reset(unit)
        transfer(0x10, 2)
        settle()
        store(vif, 0x10, 4)
        store(vif, 0x10, 8)
        transfer(0x30, 2)
        observe(unit, 'cancelled-before-payload', data_complete=True)

    store(mailbox, 0, DONE)
    code.extend((ins(4, 0, 0, -1), 0))
    length = 0x40 + len(cases) * 0x30 + 0x40
    size = MAILBOX - ENTRY + length
    elf = make_elf()[:0x100] + bytes(size)
    struct.pack_into('<8I', elf, 52, 1, 0x100, ENTRY, ENTRY, size, size, 7, 16)
    assert len(code) * 4 < PACKETS - ENTRY
    for address, words in ((ENTRY, code), (PACKETS, mark_packet + prefix + suffix)):
        struct.pack_into(f'<{len(words)}I', elf, 0x100 + address - ENTRY, *words)
    start = 0x100 + MAILBOX - ENTRY
    elf[start:] = b'\xA5' * length
    struct.pack_into('<5I', elf, start, 0, 1, len(cases), len(code), 0)
    return elf, {'entry': ENTRY, 'mailbox': MAILBOX, 'bytes': length, 'done': DONE,
                 'words': len(code), 'cases': cases}


def expected_mailbox(frozen, layout):
    """Serialize the manual-derived VSS, MARK and completed VIF payload checks."""
    fields = frozen['observations']
    if set(fields) != {case['name'] for case in layout['cases']}:
        raise ValueError('VIF STOP observation identities differ')
    result = bytearray(b'\xA5' * layout['bytes'])
    struct.pack_into('<5I', result, 0, layout['done'], 1, len(layout['cases']), layout['words'], 0)
    for case in layout['cases']:
        expected = fields[case['name']]
        if set(expected) != set(case['fields']) or 4 * len(expected) != case['bytes_written']:
            raise ValueError('VIF STOP observation fields differ')
        struct.pack_into(f'<{len(expected)}I', result, case['offset'], *(expected[name] for name in case['fields']))
    return bytes(result)
