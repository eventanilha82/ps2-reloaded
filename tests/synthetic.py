"""Original synthetic PS2 instructions and ISO metadata, with no game bytes."""
from pathlib import Path
import struct


def instruction(opcode, rs, rt, immediate):
    return (opcode << 26) | (rs << 21) | (rt << 16) | (immediate & 0xFFFF)


def make_elf():
    # Store observable results at 0x102000. Exercise a taken branch's delay
    # slot, annulled branch-likely, 64-bit registers, FPU and 128-bit LQ/SQ.
    words = [
        instruction(0x0F, 0, 8, 0x10), instruction(0x0D, 8, 8, 0x2000),
        instruction(0x09, 0, 9, 7), instruction(0x04, 9, 9, 2),
        instruction(0x09, 9, 9, 5), instruction(0x09, 0, 9, 99),
        instruction(0x2B, 8, 9, 0), instruction(0x19, 0, 16, -1),
        (16 << 16) | (16 << 11) | 0x3C, instruction(0x3F, 8, 16, 8),
        instruction(0x0F, 0, 10, 0x3F80), (0x11 << 26) | (4 << 21) | (10 << 16),
        instruction(0x0F, 0, 11, 0x4000), (0x11 << 26) | (4 << 21) | (11 << 16) | (1 << 11),
        (0x11 << 26) | (16 << 21) | (1 << 16) | (2 << 6), instruction(0x39, 8, 2, 16),
        instruction(0x1E, 8, 12, 0x20), instruction(0x1F, 8, 12, 0x30),
        instruction(0x09, 0, 13, 0), instruction(0x15, 9, 9, 1),
        instruction(0x09, 0, 13, 99), instruction(0x2B, 8, 13, 0x14),
        instruction(0x09, 0, 3, 4), 0x0C,
        instruction(0x2B, 8, 9, 0x18),  # Must never execute after Exit.
    ]
    data = bytearray(0x100 + 0x2040)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0x100000, 52, 0, 0x20924001, 52, 32, 1, 40, 0, 0)
    struct.pack_into("<8I", data, 52, 1, 0x100, 0x100000, 0x100000, 0x2040, 0x4000, 7, 16)
    struct.pack_into(f"<{len(words)}I", data, 0x100, *words)
    struct.pack_into("<4I", data, 0x2120, 0x01234567, 0x89ABCDEF, 0x13579BDF, 0x2468ACE0)
    return data


def directory_record(name, sector, size, flags=0):
    name = name if isinstance(name, bytes) else name.encode("ascii")
    length = 33 + len(name) + (len(name) % 2 == 0)
    record = bytearray(length)
    record[0] = length
    struct.pack_into("<I", record, 2, sector)
    struct.pack_into(">I", record, 6, sector)
    struct.pack_into("<I", record, 10, size)
    struct.pack_into(">I", record, 14, size)
    record[25] = flags
    struct.pack_into("<H", record, 28, 1)
    struct.pack_into(">H", record, 30, 1)
    record[32] = len(name)
    record[33:33 + len(name)] = name
    return record


def make_iso(destination: Path, boot="SMOK_000.00", *, elf=None, cnf=None):
    elf = make_elf() if elf is None else elf
    if cnf is None:
        cnf = f"BOOT2 = cdrom0:\\{boot};1\r\nVER = 1.00\r\nVMODE = NTSC\r\n".encode()
    sectors = max(32, 22 + (len(elf) + 2047) // 2048)
    iso = bytearray(sectors * 2048)
    pvd = memoryview(iso)[16 * 2048:17 * 2048]
    pvd[:7] = b"\x01CD001\x01"
    pvd[40:72] = b"PS2RECOMP_SYNTHETIC".ljust(32, b" ")
    struct.pack_into("<I", pvd, 80, sectors)
    struct.pack_into(">I", pvd, 84, sectors)
    struct.pack_into("<H", pvd, 128, 2048)
    struct.pack_into(">H", pvd, 130, 2048)
    pvd[156:190] = directory_record(b"\x00", 20, 2048, 2)
    iso[17 * 2048:17 * 2048 + 7] = b"\xffCD001\x01"
    records = b"".join([
        directory_record(b"\x00", 20, 2048, 2), directory_record(b"\x01", 20, 2048, 2),
        directory_record("SYSTEM.CNF;1", 21, len(cnf)), directory_record(boot + ";1", 22, len(elf)),
    ])
    iso[20 * 2048:20 * 2048 + len(records)] = records
    iso[21 * 2048:21 * 2048 + len(cnf)] = cnf
    iso[22 * 2048:22 * 2048 + len(elf)] = elf
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_bytes(iso)
    return destination

