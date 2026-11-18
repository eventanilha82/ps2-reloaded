"""Own SetGsCrt program; data-only mode variants and finite stop verification."""
import hashlib
import re
import struct

from synthetic import instruction as ins, make_elf

MODES = {
    "uninitialized": (0, 0, 0, 0),
    "ntsc-i": (1, 1, 2, 0),
    "ntsc-p": (1, 0, 2, 0),
    "pal-i": (1, 1, 3, 0),
    "pal-p": (1, 0, 3, 0),
    "480p": (1, 0, 0x50, 0),
}
DONE = 0x43525431


def fixture(mode="ntsc-i"):
    """Same AOT code for every mode; inputs live at EE address 0x102000."""
    words = [ins(15, 0, 8, 0x10), ins(13, 8, 8, 0x2000), ins(35, 8, 9, 0)]
    skip = len(words)
    words += [0, 0, ins(35, 8, 4, 4), ins(35, 8, 5, 8), ins(35, 8, 6, 12),
              ins(9, 0, 3, 2), 0x0C]  # SetGsCrt(interlace, mode, field).
    words[skip] = ins(4, 9, 0, len(words) - skip - 1)
    words += [ins(15, 0, 8, 0x10), ins(13, 8, 8, 0x2000), ins(15, 0, 9, 0x4352),
              ins(13, 9, 9, 0x5431), ins(43, 8, 9, 16), ins(4, 0, 0, -1), 0]
    code = struct.pack(f"<{len(words)}I", *words)
    data = make_elf()
    data[0x100:] = bytes(len(data) - 0x100)
    struct.pack_into("<8I", data, 52, 1, 0x100, 0x100000, 0x100000, 0x2020, 0x4000, 7, 16)
    data[0x100:0x100 + len(code)] = code
    struct.pack_into("<5I", data, 0x2100, *MODES[mode], 0)
    return data, {"mailbox": 0x102000, "bytes": 32, "input": list(MODES[mode]),
                  "done": DONE, "code_bytes": len(code),
                  "code_sha256": hashlib.sha256(code).hexdigest()}


def read_result(log, layout, frames):
    """Reject fallback, incomplete data and any stop other than the frame cap."""
    stops = re.findall(r"\[ee\] stopped after (\d+) frames, (\d+) cycles: ([^\n]+)", log)
    if (len(stops) != 1 or int(stops[0][0]) != frames or stops[0][2] != "frame limit reached"
            or any(s in log for s in ("no translated code", "HOST_ERROR:", "UNSUPPORTED_HOST_CALL:"))):
        raise ValueError("Missing intended finite timing stop or unexpected fallback/error")
    rows = re.findall(r"\[peek\] ([0-9a-fA-F]{8}):((?: [0-9a-fA-F]{8}){4})", log)
    mailbox = [int(w, 16) for address, words in rows
               if int(address, 16) in (layout["mailbox"], layout["mailbox"] + 16)
               for w in words.split()]
    if mailbox != layout["input"] + [layout["done"], 0, 0, 0]:
        raise ValueError("Incomplete CRT fixture mailbox")
    return {"frames": frames, "cycles": int(stops[0][1]), "mailbox": mailbox}
