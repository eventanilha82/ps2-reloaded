"""Synthetic VIF pointer transfers with VU reads and relative UNPACK writes."""

import struct

from dma_fixture import SLOT_BYTES, build
from vu_p_timing_fixture import NOP, program


EMPTY = 0xCCCCCCCC
START = 0x14000000
START_WAIT_GIF = 0x15000000
CONTINUE = 0x17000000
FLUSHE = 0x10000000
RESULT = 0x60
FIRST = (0x10203040, 0x50607080, 0x90A0B0C0, 0xD0E0F001)
SECOND = (0x03E1C2A3, 0x84654627, 0x18395A7B, 0x9CBDDEFF)


def read_pointers(unit, address):
    lower = [0x800206BD, NOP]  # XITOP VI02.
    if unit:
        lower = [0x800106BC, *lower, 0x0B010000 | address]  # XTOP VI01, ISW.x VI01.
    lower.extend([0x0B020000 | (address + 1), NOP, NOP])  # ISW.x VI02.
    return program(lower, len(lower) - 2)


def fixture():
    observations, inputs = [], []

    def add(name, unit, setup, inputs_before, inputs_after, itop, next_itop, second, reads):
        vif = 0x10003800 + unit * 0x400
        vu = 0x11004000 + unit * 0x8000
        first_code = read_pointers(unit, RESULT)
        second_code = read_pointers(unit, RESULT + 2)
        micro = first_code + second_code
        entry = len(first_code) // 2
        packet = [0x01000101, *setup, 0x4A000000 | ((len(micro) // 2) << 16), *micro,
                  0x04000000 | itop, *inputs_before, START, FLUSHE, *inputs_after]
        if second is not None:
            packet.extend((0x04000000 | next_itop, second | (0 if second == CONTINUE else entry), FLUSHE))
        packet += [0] * (-len(packet) % 4)

        fields = [('ITOPS', vif + 0x90), ('ITOP', vif + 0xD0), ('STAT', vif),
                  ('first_XTOP', vu + RESULT * 16), ('first_XITOP', vu + (RESULT + 1) * 16),
                  ('second_XTOP', vu + (RESULT + 2) * 16), ('second_XITOP', vu + (RESULT + 3) * 16)]
        if unit:
            fields.extend((('BASE', vif + 0xA0), ('OFST', vif + 0xB0), ('TOPS', vif + 0xC0), ('TOP', vif + 0xE0)))
            for name_, qword in reads:
                fields.extend((f'{name_}.{lane}', vu + qword * 16 + lane * 4) for lane in range(4))
        observations.append({'name': name, 'offset': 0x40 + len(observations) * SLOT_BYTES,
                             'bytes_written': 4 * (1 + len(fields)),
                             'fields': ['initial_VPS', *(field for field, _ in fields)]})
        inputs.append((unit, vif, vu, [packet], [(address, 0xFFFFFFFF) for _, address in fields],
                       4096 if unit else 1024, EMPTY))

    for name, itop, next_itop, second in (
        ('vif0-in-range', 0xFE, 0x20, START),
        ('vif0-overflow-call', 0x100, 0x3A5, START),
        ('vif0-overflow-continue', 0x182, 0x2FE, CONTINUE),
    ):
        add(name, 0, [], [], [], itop, next_itop, second, [])

    for name, base, offset, second, relative in (
        ('vif1-in-range', 0x080, 0x025, START, True),
        ('vif1-last-qword', 0x3F0, 0x00F, START, True),
        ('vif1-before-wrap-latch', 0x3F0, 0x010, None, True),
        ('vif1-wrap-call', 0x3F0, 0x010, START, True),
        ('vif1-wrap-wait-gif', 0x3E0, 0x060, START_WAIT_GIF, True),
        ('vif1-wrap-continue', 0x3FF, 0x3FF, CONTINUE, True),
        ('vif1-absolute-unpack', 0x080, 0x025, CONTINUE, False),
    ):
        base_destination = (base + 6) % 1024
        alternate_destination = (base + offset + 6) % 1024
        second_destination = alternate_destination if relative else 6
        reads = [('first_vector', base_destination), ('second_vector', second_destination),
                 ('unused_vector', 0x3F if relative else alternate_destination)]
        add(name, 1, [0x03000000 | base, 0x02000000 | offset], [0x6C018006, *FIRST],
            [(0x6C018006 if relative else 0x6C010006), *SECOND], 0x182, 0x3A5, second, reads)
    return build(observations, inputs)


def encode_mailbox(observations, layout):
    """Serialize frozen observations and the original driver's canaries."""
    if set(observations) != {case["name"] for case in layout["cases"]}:
        raise ValueError("VIF pointer observation cases differ")
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<5I", result, 0, layout["done"], 1, len(layout["cases"]), layout["words"], 0)
    for case in layout["cases"]:
        fields = case["fields"]
        values = observations[case["name"]]
        if set(values) != set(fields) or case["bytes_written"] != 4 * len(fields):
            raise ValueError(f"VIF pointer observation fields differ: {case['name']}")
        struct.pack_into(f"<{len(fields)}I", result, case["offset"], *(values[field] for field in fields))
    return bytes(result)


def expected_mailbox(frozen, layout):
    return encode_mailbox(frozen["observations"], layout)
