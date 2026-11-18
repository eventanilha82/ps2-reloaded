"""Own GetOsdConfigParam probe; defaults are profile data, not PS2 constants."""
import struct

from synthetic import instruction as ins, make_elf


def fixture():
    # Query into 0x102000 and mark completion at +16. V0 is recorded at +4
    # for diagnosis only: the GetOsdConfigParam interface returns void.
    words = [ins(15, 0, 4, 0x10), ins(13, 4, 4, 0x2000), ins(9, 0, 3, 0x4B), 0x0C,
             ins(15, 0, 8, 0x10), ins(13, 8, 8, 0x2000), ins(43, 8, 2, 4),
             ins(15, 0, 9, 0x4352), ins(13, 9, 9, 0x5431), ins(43, 8, 9, 16),
             ins(4, 0, 0, -1), 0]
    data = make_elf()
    data[0x100:] = bytes(len(data) - 0x100)
    struct.pack_into("<8I", data, 52, 1, 0x100, 0x100000, 0x100000, 0x2020, 0x4000, 7, 16)
    struct.pack_into(f"<{len(words)}I", data, 0x100, *words)
    struct.pack_into("<5I", data, 0x2100, 0xA5A5A5A5, 0, 0, 0, 0)
    return data, {"entry": 0x100000, "mailbox": 0x102000, "bytes": 32,
                  "done_offset": 16, "done": 0x43525431, "undefined_V0_offset": 4}
