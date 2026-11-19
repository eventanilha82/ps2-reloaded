"""Own EE/DMA transport for published VIF interrupt-stall observations."""
import struct

from dma_fixture import TABLE, build
from ee_fixture import DONE
from synthetic import instruction as ins

INTERRUPTS = (
    ("NOP(I)", [0x80000000]),
    ("MARK(I)", [0x8700BEEF]),
    ("STMASK(I)", [0xA0000000, 0xFFFFFFFF]),
)


def fixture():
    cases, inputs = [], []
    for unit in (0, 1):
        vif, vu = 0x10003800 + unit * 0x400, 0x11004000 + unit * 0x8000
        for name, command in INTERRUPTS:
            packet = [0x20000000, 0xAAAAAAAA, *command, 0x20000000, 0xBBBBBBBB,
                      0, 0, 0x20000000, 0xCCCCCCCC]
            packet += [0] * (12 - len(packet))
            assert len(packet) == 12
            cases.append({"name": f"vif{unit}-{name}", "group": "interrupt", "unit": unit,
                          "source_test": name, "offset": 0x40 + len(cases) * 288,
                          "bytes_written": 12})
            inputs.append((unit, vif, vu, [packet],
                           [(vif + 0x70, 0xFFFFFFFF), (vif, 0xFFFFFFFF)], 1, 0))
    elf, layout = build(cases, inputs)
    words = list(struct.unpack_from(f"<{layout['words']}I", elf, 0x100))
    # IRQ cases intentionally leave VIF stalled. The bounded poll loop is
    # a settling interval, not a DMA-completion or physical-timing assertion.
    changes = {}
    patterns = [
        (lambda word: word >> 26 == 4 and (word >> 21) & 31 == 13
         and (word >> 16) & 31 == 0, 0, "completion-shortcut"),
        (lambda word: word == ((20 << 21) | (13 << 16) | (20 << 11) | 0x25),
         0, "timeout-accumulator"),
        (lambda word: word == ins(9, 0, 11, 4096), ins(0x23, 8, 11, 52), "settling-budget"),
    ]
    for predicate, replacement, name in patterns:
        positions = [i for i, word in enumerate(words) if predicate(word)]
        assert len(positions) == 1, (name, positions)
        words[positions[0]] = replacement
        changes[name] = layout["entry"] + positions[0] * 4
    # Cancel the previous channel before reset/start. A stalled DMA may
    # retain STR, so the next case must not inherit its channel state.
    at = next(i for i, word in enumerate(words) if word == ins(0x23, 8, 17, 4)) + 1
    shifted = []
    for index, word in enumerate(words):
        if word >> 26 in (4, 5):
            offset = word & 0xFFFF
            if offset & 0x8000:
                offset -= 0x10000
            target = index + 1 + offset
            source_new, target_new = index + (index >= at), target + (target >= at)
            word = (word & 0xFFFF0000) | ((target_new - source_new - 1) & 0xFFFF)
        if index == at:
            shifted.append(ins(0x2B, 17, 0, 0))
        shifted.append(word)
    words = shifted
    assert len(words) == layout["words"] + 1
    for name, pc in list(changes.items()):
        if pc >= layout["entry"] + at * 4:
            changes[name] = pc + 4
    changes["cancel_previous_DMA"] = layout["entry"] + at * 4
    layout["words"] = len(words)
    struct.pack_into("<I", elf, 0x100 + layout["mailbox"] - layout["entry"] + 12, len(words))
    struct.pack_into(f"<{len(words)}I", elf, 0x100, *words)
    for index in range(len(cases)):
        struct.pack_into("<I", elf, 0x100 + TABLE - layout["entry"] + index * 64 + 52, 4096)
    layout.update(driver_changes_PC=changes, settle_iterations_from_descriptor=52,
                  poll_mode="fixed bounded settle, no DMA completion assertion")
    return elf, layout


def expected_mailbox(frozen, layout):
    """Copy published MASK/STAT words; reset/header/guards are own contracts."""
    observations = frozen["observations"]
    if len(observations) != len(layout["cases"]):
        raise ValueError("VIF IRQ observation count differs")
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<4I", result, 0, DONE, 1, len(layout["cases"]), layout["words"])
    struct.pack_into("<I", result, 16, 0)
    for case, row in zip(layout["cases"], observations):
        if not row or row[0] != case["name"] or len(row) != case["bytes_written"] // 4 + 1:
            raise ValueError("VIF IRQ observation identity differs")
        struct.pack_into("<3I", result, case["offset"], *(int(word, 16) for word in row[1:]))
    return bytes(result)
