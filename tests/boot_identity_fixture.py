"""Own MIPS program observes the argc/argv supplied by the real boot path."""
from pathlib import Path
import struct

from synthetic import instruction as ins, make_elf

MAILBOX = 0x102000
CAPACITY = 64
DONE = 0x424F4F54


def fixture():
    # Preserve startup a0/a1 before the program changes any argument register.
    words = [ins(15, 0, 8, 0x10), ins(13, 8, 8, 0x2000),
             ins(43, 8, 4, 0), ins(35, 5, 9, 0)]
    for offset in range(CAPACITY):
        words += [ins(36, 9, 10, offset), ins(40, 8, 10, 8 + offset)]
    words += [ins(15, 0, 10, DONE >> 16), ins(13, 10, 10, DONE & 0xFFFF),
              ins(43, 8, 10, 4)]
    # Retain the native integration gate's SetGsCrt coverage after observing
    # startup arguments: interlaced NTSC, frame mode.
    words += [ins(9, 0, 4, 1), ins(9, 0, 5, 2), ins(9, 0, 6, 0),
              ins(9, 0, 3, 2), 0x0C, ins(4, 0, 0, -1), 0]
    data = make_elf()
    data[0x100:] = bytes(len(data) - 0x100)
    struct.pack_into("<8I", data, 52, 1, 0x100, 0x100000, 0x100000, 0x2040, 0x4000, 7, 16)
    struct.pack_into(f"<{len(words)}I", data, 0x100, *words)
    return data


def read_ram(path, boot):
    with Path(path).open("rb") as source:
        source.seek(MAILBOX)
        data = source.read(8 + CAPACITY)
    if len(data) != 8 + CAPACITY:
        raise ValueError("Incomplete boot identity mailbox")
    argc, done = struct.unpack_from("<II", data)
    actual = data[8:].split(b"\0", 1)[0].decode("ascii")
    expected = "cdrom0:\\" + boot.upper() + ";1"
    if argc != 1 or done != DONE or actual != expected:
        raise ValueError(f"Guest boot argv[0] differs: argc={argc}, done={done:#x}, "
                         f"observed={actual!r}, expected={expected!r}")
    return {"argc": argc, "argv0": actual, "done": done}
