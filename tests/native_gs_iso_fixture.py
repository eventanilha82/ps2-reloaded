"""Own MIPS native-GS fixture; no game data or replacement GS/VU model."""
import struct

from boot_identity_fixture import fixture as boot_fixture
from synthetic import instruction as ins

COLOR = 0x80553311
PIXEL_MAILBOX = 0x102100
BOOT_CONFIG = b'  boot2 = CDROM0:/smok_000.00;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n'

def _graphics_fixture(color=COLOR):
    data = boot_fixture()
    end = data.index(struct.pack('<3I', 0x0c, ins(4, 0, 0, -1), 0), 0x100) + 4
    words = list(struct.unpack('<' + 'I' * ((end - 0x100) // 4), data[0x100:end]))
    assert words[-5:] == [ins(9, 0, 4, 1), ins(9, 0, 5, 2), ins(9, 0, 6, 0), ins(9, 0, 3, 2), 0x0c]
    words[-5] = ins(9, 0, 4, 0)  # Progressive NTSC for a fixed own scanout.
    privileged = [(0x00, 1), (0x10, (32 << 3) | (2 << 21)), (0x20, 0),
                  (0x70, 1 << 9), (0x80, (63 << 32) | (63 << 44))]
    words += [ins(15, 0, 8, 0x10), ins(13, 8, 8, 0x1800), ins(15, 0, 9, 0x1200)]
    for index, (address, value) in enumerate(privileged):
        struct.pack_into('<Q', data, 0x1900 + index * 8, value)
        words += [ins(0x37, 8, 10, index * 8), ins(0x3f, 9, 10, address)]
    draw = [(0x1a, 1), (0x4c, 1 << 16), (0x4e, 1 << 32), (0x18, 0),
            (0x40, (63 << 16) | (63 << 48)), (0x47, 0x30000), (0x46, 1),
            (0x00, 3), (0x01, color | (0x3f800000 << 32)),
            (0x05, 0), (0x05, 128 * 16), (0x05, (128 * 16) << 16)]
    readback = [(0x50, 1 << 16), (0x51, 0), (0x52, 2 | (2 << 32)), (0x53, 1)]
    packet = bytearray()
    for registers in (draw, readback):
        packet += struct.pack('<QQ', len(registers) | (1 << 15) | (1 << 60), 0x0e)
        packet += b''.join(struct.pack('<QQ', value, reg) for reg, value in registers)
    assert len(packet) == 18 * 16
    data[0x1100:0x1100 + len(packet)] = packet
    words += [ins(15, 0, 8, 0x10), ins(13, 8, 8, 0x1000),
              ins(15, 0, 9, 0x1000), ins(13, 9, 9, 0x6000)]
    for offset in range(0, len(packet), 16):
        words += [ins(0x1e, 8, 10, offset), ins(0x1f, 9, 10, 0)]
    # Proper GS -> VIF1 direction, then one qword for a 2x2 CT32 readback.
    words += [ins(15, 0, 8, 0x1200), ins(9, 0, 9, 1), ins(0x3f, 8, 9, 0x1040),
              ins(15, 0, 8, 0x1000), ins(15, 0, 9, 0x80), ins(0x2b, 8, 9, 0x3c00),
              ins(0x1e, 8, 10, 0x5000), ins(15, 0, 9, 0x10), ins(13, 9, 9, 0x2100),
              ins(0x1f, 9, 10, 0), ins(0x2b, 8, 0, 0x3c00),
              ins(15, 0, 9, 0x1200), ins(0x3f, 9, 0, 0x1040)]
    # Exercise ordinary EE MMIO polling while the guest waits for frame limits.
    words += [ins(15, 0, 8, 0x1000), ins(13, 8, 8, 0xf000),
              ins(0x23, 8, 9, 0), ins(4, 0, 0, -2), 0]
    assert len(words) * 4 < 0x1000
    struct.pack_into('<' + 'I' * len(words), data, 0x100, *words)
    return data


DISCOVERED_ENTRY = 0x110000
DISCOVERY_MAILBOX = 0x102200
DISCOVERY_VALUE = 0x51A7
VU_MAILBOX = 0x102204
VU_VALUE = 37


def fixture(color=COLOR, run_vu=True):
    data = _graphics_fixture(color)
    tail = [ins(15, 0, 8, 0x1000), ins(13, 8, 8, 0xF000),
            ins(0x23, 8, 9, 0), ins(4, 0, 0, -2), 0]
    at = data.index(struct.pack('<5I', *tail), 0x100)
    words = list(struct.unpack(f'<{(at - 0x100) // 4}I', data[0x100:at]))
    # argc is known by the guest but not static analysis. Derive the target
    # from it, without embedding an address-taken literal for the analyzer.
    # The first exploration discovers this entry; the next adds a source unit.
    call = [(4 << 16) | (9 << 11) | (16 << 6), ins(15, 0, 10, 0x10),
            (9 << 21) | (10 << 16) | (9 << 11) | 0x21,
            (9 << 21) | (31 << 11) | 9, 0]
    # Own VU1 IADDIU vi13,vi00,37; ISW.xyzw vi13,0x1d(vi00) with E-bit;
    # delay-slot NOP. The EE observes the integer store in mapped VU DMEM.
    # Reuse the original VIF decoder, recorder and vurecomp; no VU model here.
    micro = [0x4A030000, 0x100D0025, 0x000002FF, 0x0BED001D, 0x400002FF,
             0x80000030, 0x000002FF, 0x14000000 if run_vu else 0]
    upload = [ins(15, 0, 8, 0x10), ins(13, 8, 8, 0x3000),
              ins(15, 0, 9, 0x1000), ins(13, 9, 9, 0x5000),
              ins(0x1E, 8, 10, 0), ins(0x1F, 9, 10, 0),
              ins(0x1E, 8, 10, 16), ins(0x1F, 9, 10, 0)]
    # Observe the VU's integer store through mapped DMEM; wait for completion.
    # The control with MSCAL removed keeps the mailbox zero and reaches the
    # frame limit in this loop, rather than producing a vacuous zero-call pass.
    upload += [ins(15, 0, 8, 0x1100), ins(13, 8, 8, 0xC1D0),
               ins(15, 0, 9, 0x10), ins(13, 9, 9, 0x2204), ins(9, 0, 11, VU_VALUE),
               ins(0x23, 8, 10, 0), ins(0x2B, 9, 10, 0), ins(5, 10, 11, -3), 0]
    words = call + words + upload + tail
    assert len(words) * 4 < 0x1000
    data.extend(bytes(0x10200 - len(data)))
    size = len(data) - 0x100
    struct.pack_into('<8I', data, 52, 1, 0x100, 0x100000, 0x100000, size, size, 7, 16)
    struct.pack_into(f'<{len(words)}I', data, 0x100, *words)
    struct.pack_into('<8I', data, 0x3100, *micro)
    function = [ins(15, 0, 8, 0x10), ins(13, 8, 8, 0x2200),
                ins(13, 0, 9, DISCOVERY_VALUE), ins(0x2B, 8, 9, 0), (31 << 21) | 8, 0]
    struct.pack_into('<6I', data, 0x100 + DISCOVERED_ENTRY - 0x100000, *function)
    return data
