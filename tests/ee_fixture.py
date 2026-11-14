"""Original finite R5900 fixture; the same ELF runs in independent executors.

Each case stores observed register/memory bits into a 16-byte mailbox slot.
There is no instruction interpreter or numerical oracle in this generator.
"""
import re
import struct

from synthetic import instruction as ins, make_elf

ENTRY = 0x100000
MAILBOX = 0x102000
DONE = 0x52454131


def fixture():
    words = [ins(0x0F, 0, 8, 0x10), ins(0x0D, 8, 8, 0x2000)]
    cases = []

    def literal(reg, value):
        return [ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)]

    def case(name, group, body, *, result=11, width=8):
        offset = 0x40 + len(cases) * 16
        start = ENTRY + 4 * len(words)
        words.extend(body)
        if result is not None:
            words.append(ins({4: 0x2B, 8: 0x3F, 16: 0x1F}[width], 8, result, offset))
        cases.append({"name": name, "group": group, "offset": offset,
                      "bytes_written": width, "start_pc": start,
                      "end_pc": ENTRY + 4 * len(words)})
        return offset

    # R-type instruction fields are explicit to keep this a finite fixture.
    case("addu-wrap32", "integer", literal(9, 0x7FFFFFFF) + [ins(9, 0, 10, 1), (9 << 21) | (10 << 16) | (11 << 11) | 0x21])
    case("subu-wrap32", "integer", literal(9, 0x80000000) + [ins(9, 0, 10, 1), (9 << 21) | (10 << 16) | (11 << 11) | 0x23])
    case("lui-sign-extension", "integer", literal(11, 0xDEADBEEF))
    case("daddiu-negative", "integer", [ins(0x19, 0, 11, -1)])
    case("dsll32", "integer", [ins(0x19, 0, 9, -1), (9 << 16) | (11 << 11) | 0x3C])
    case("dsrl63", "integer", [ins(0x19, 0, 9, -1), (9 << 16) | (11 << 11) | (31 << 6) | 0x3E])
    case("dsra63", "integer", [ins(0x19, 0, 9, -1), (9 << 16) | (11 << 11) | (31 << 6) | 0x3F])
    case("sra31", "integer", literal(9, 0x80000000) + [(9 << 16) | (11 << 11) | (31 << 6) | 0x03])
    case("dsllv63", "integer", [ins(9, 0, 9, 1), ins(9, 0, 10, 63), (10 << 21) | (9 << 16) | (11 << 11) | 0x14])
    case("slt-signed64", "integer", [ins(0x19, 0, 9, -1), (9 << 21) | (11 << 11) | 0x2A])
    case("sltu-unsigned64", "integer", [ins(0x19, 0, 9, -1), (9 << 16) | (11 << 11) | 0x2B])
    case("movz-taken", "integer", [ins(9, 0, 9, 7), ins(9, 0, 11, 5), (9 << 21) | (11 << 11) | 0x0A])
    case("movn-not-taken", "integer", [ins(9, 0, 9, 7), ins(9, 0, 11, 5), (9 << 21) | (11 << 11) | 0x0B])
    case("zero-register", "integer", [ins(9, 0, 0, 123), (11 << 11) | 0x25])

    case("branch-delay-taken", "control", [ins(9, 0, 11, 1), ins(4, 0, 0, 2), ins(9, 11, 11, 4), ins(9, 0, 11, 99)])
    case("branch-likely-annul", "control", [ins(9, 0, 11, 7), ins(0x15, 11, 11, 1), ins(9, 0, 11, 99)])
    # The subroutine is eight words after this case's start; return is word 5.
    pc = ENTRY + 4 * len(words)
    target = pc + 8 * 4
    offset = 0x40 + len(cases) * 16
    body = literal(12, target) + [ins(9, 0, 11, 0), (12 << 21) | (31 << 11) | 0x09,
                                ins(9, 11, 11, 1), ins(9, 11, 11, 4), ins(4, 0, 0, 4), 0,
                                ins(9, 11, 11, 2), (31 << 21) | 0x08, 0,
                                ins(0x3F, 8, 11, offset), ins(0x3F, 8, 31, offset + 8)]
    case("jalr-link-delay-return", "control", body, result=None, width=16)

    for name, opcode, at in [("lb-sign", 0x20, 0xE03), ("lbu-zero", 0x24, 0xE03),
                              ("lh-sign", 0x21, 0xE02), ("lhu-zero", 0x25, 0xE00),
                              ("lw-sign", 0x23, 0xE00), ("lwu-zero", 0x27, 0xE00),
                              ("ld-64", 0x37, 0xE08)]:
        case(name, "memory", [ins(opcode, 8, 11, at)])
    case("lq-sq-128", "memory", [ins(0x1E, 8, 11, 0xE00)], width=16)
    case("ldl-ldr-unaligned", "memory", [ins(0x19, 0, 11, 0), ins(0x1A, 8, 11, 0xE09), ins(0x1B, 8, 11, 0xE02)])
    case("swl-swr-neighbors", "memory", literal(9, 0x12345678) + [ins(0x2A, 8, 9, 0xD06), ins(0x2E, 8, 9, 0xD03), ins(0x1E, 8, 11, 0xD00)], width=16)
    case("sdl-sdr-neighbors", "memory", [ins(0x37, 8, 9, 0xE08), ins(0x2C, 8, 9, 0xD2C), ins(0x2D, 8, 9, 0xD25), ins(0x1E, 8, 11, 0xD20)], width=16)

    for name, opcode, a, b in [("mult-signed", 0x18, 0xFFFF7FFF, 0x00010001),
                                ("multu", 0x19, 0xFFFFFFFF, 2),
                                ("div-signed", 0x1A, 0xFFFFFFF9, 3),
                                ("divu", 0x1B, 0xFFFFFFF9, 3)]:
        offset = 0x40 + len(cases) * 16
        body = literal(9, a) + literal(10, b) + [(9 << 21) | (10 << 16) | opcode,
                 (11 << 11) | 0x12, (12 << 11) | 0x10, ins(0x3F, 8, 11, offset), ins(0x3F, 8, 12, offset + 8)]
        case(name, "hi-lo", body, result=None, width=16)

    for name, function, subop in [("paddw", 8, 0), ("paddsw-saturation", 8, 16),
                                   ("pextlw", 8, 18), ("ppacw", 8, 19),
                                   ("pcpyld", 9, 14), ("pxor", 9, 19)]:
        body = [ins(0x1E, 8, 9, 0xF00), ins(0x1E, 8, 10, 0xF10),
                (0x1C << 26) | (9 << 21) | (10 << 16) | (11 << 11) | (subop << 6) | function]
        case(name, "mmi", body, width=16)

    # Finite arithmetic values only. Exception flags, inexact division, NaN-like
    # encodings and control-register behavior require their own oracle coverage.
    fpu = [("add", 0, 0x3F800000, 0x40000000), ("sub", 1, 0x40400000, 0x3F800000),
           ("mul", 2, 0xBFC00000, 0x40000000), ("div-exact", 3, 0x40C00000, 0x40000000),
           ("sqrt-exact", 4, 0, 0x41100000), ("abs", 5, 0xC0600000, 0),
           ("mov", 6, 0x3FA00000, 0), ("neg-zero", 7, 0, 0),
           ("rsqrt-exact", 0x16, 0x40C00000, 0x41100000),
           ("max", 0x28, 0xBF800000, 0x40000000), ("min", 0x29, 0xBF800000, 0x40000000),
           ("cvt-w-s", 0x24, 0xC0700000, 0)]
    for name, function, a, b in fpu:
        body = literal(9, a) + literal(10, b) + [(0x11 << 26) | (4 << 21) | (9 << 16),
               (0x11 << 26) | (4 << 21) | (10 << 16) | (1 << 11),
               (0x11 << 26) | (16 << 21) | ((0 if function in (5, 6, 7, 0x24) else 1) << 16) | (2 << 6) | function]
        # SQRT uses ft, other unary operations ignore ft.
        case("fpu-" + name, "fpu", body + [ins(0x39, 8, 2, 0x40 + len(cases) * 16)], result=None, width=4)
    body = literal(9, 0xFFFFFFFD) + [(0x11 << 26) | (4 << 21) | (9 << 16),
            (0x11 << 26) | (20 << 21) | (2 << 6) | 0x20]
    case("fpu-cvt-s-w", "fpu", body + [ins(0x39, 8, 2, 0x40 + len(cases) * 16)], result=None, width=4)
    body = literal(9, 0xBF800000) + literal(10, 0x3F800000) + [(0x11 << 26) | (4 << 21) | (9 << 16),
            (0x11 << 26) | (4 << 21) | (10 << 16) | (1 << 11),
            (0x11 << 26) | (16 << 21) | (1 << 16) | 0x34,
            ins(9, 0, 11, 0), (0x11 << 26) | (8 << 21) | (1 << 16) | 2,
            ins(9, 0, 11, 1), ins(9, 0, 11, 99)]
    case("fpu-compare-bc1t-delay", "fpu", body)

    words += literal(9, DONE) + [ins(0x2B, 8, 9, 0), ins(4, 0, 0, -1), 0]
    assert len(words) * 4 < 0x2000
    data = make_elf()
    data.extend(bytes(0x3100 - len(data)))
    struct.pack_into("<8I", data, 52, 1, 0x100, ENTRY, ENTRY, 0x3000, 0x4000, 7, 16)
    struct.pack_into(f"<{len(words)}I", data, 0x100, *words)
    length = 0x40 + len(cases) * 16
    data[0x2100:0x2100 + length] = b"\xA5" * length
    struct.pack_into("<4I", data, 0x2100, 0, 1, len(cases), len(words))
    data[0x2E00:0x2E40] = b"\xA5" * 64  # unaligned-store destination neighborhoods
    struct.pack_into("<4I", data, 0x2F00, 0x80FF7F01, 0xAABBCCDD, 0x11223344, 0x55667788)
    struct.pack_into("<4I", data, 0x3000, 0x7FFFFFFF, 0x80000000, 0x000000FF, 0xFFFFFFFF)
    struct.pack_into("<4I", data, 0x3010, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000)
    return data, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length,
                  "done": DONE, "words": len(words), "cases": cases}


def read_mailbox(log, layout, frames):
    """Read the last complete PEEK region, after a verified frame-limit stop."""
    halt = rf"\[ee\] stopped after {frames} frames, \d+ cycles: frame limit reached"
    if not re.search(halt, log) or "no translated code" in log:
        raise ValueError("Missing requested frame-limit stop or untranslated code")
    data = bytearray()
    for line in log.splitlines():
        match = re.fullmatch(r"\[peek\] ([0-9a-fA-F]{8}):((?: [0-9a-fA-F]{8}){4})", line)
        if not match:
            continue
        address = int(match[1], 16)
        if address == layout["mailbox"]:
            data.clear()
        if address != layout["mailbox"] + len(data):
            raise ValueError("Noncontiguous PEEK region")
        data.extend(struct.pack("<4I", *(int(v, 16) for v in match[2].split())))
    if len(data) != layout["bytes"]:
        raise ValueError("Incomplete PEEK region")
    if struct.unpack_from("<4I", data) != (DONE, 1, len(layout["cases"]), layout["words"]):
        raise ValueError("Incomplete or incompatible fixture mailbox")
    return bytes(data)
