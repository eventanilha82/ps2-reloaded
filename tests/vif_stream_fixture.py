"""Own DMA stream; observe one UNPACK before and after payload continuation."""
import struct

from dma_fixture import build, TABLE, SLOT_BYTES
from ee_fixture import DONE
from synthetic import instruction as ins


def fixture(history=False):
    """history=True constructs the separate reset-abort diagnostic."""
    cases, inputs, resets = [], [], []

    def add(name, unit, mode, masked, prefix, packet, reset, stage):
        vif = 0x10003800 + unit * 0x400
        vu = 0x11004000 + unit * 0x8000
        reads = [(vif, 3), (vif + 0x60, 0xFFFFFFFF), (vif + 0x80, 0xFFFFFFFF)]
        reads += [(vif + 0x100 + j * 16, 0xFFFFFFFF) for j in range(4)]
        reads += [(vu + j * 4, 0xFFFFFFFF) for j in range(16)]
        cases.append({
            "name": name, "unit": unit, "mode": mode, "masked": masked,
            "prefix": prefix, "reset": reset, "stage": stage,
            "offset": 0x40 + len(cases) * SLOT_BYTES,
            "bytes_written": 4 * (1 + len(reads)),
        })
        # Continuation retains the observed target; the common driver's clear
        # writes one unrelated word instead of erasing the partial-command data.
        clear_base = vu if stage != "continue" else vu + 0x800
        clear_words = 16 if stage != "continue" else 1
        inputs.append((unit, vif, clear_base, [packet], reads, clear_words, 0xDEADC0DE))
        resets.append(reset)

    def header(mode, masked):
        return [
            0, 0, 0x01000404, 0x30000000, 0x1000, 0x2000, 0x3000, 0x4000,
            0x31000000, 0x11111111, 0x22222222, 0x33333333, 0x44444444,
            0x20000000, 0xE4E4E4E4, 0x05000000 | mode, 0, 0, 0,
            0x6C040000 | (0x10000000 if masked else 0),
        ]

    if history:
        for unit in (0, 1):
            for name, stage, prefix, seed in [
                ("aborted", "aborted", 3, 0xAA000000),
                ("after-reset", "complete", 4, 0xBB000000),
                ("clean-complete", "complete", 4, 0xCC000000),
            ]:
                packet = header(0, False) + [seed + i for i in range(prefix * 4)]
                if prefix == 4:
                    packet += [0x10000000, 0, 0, 0]
                add(f"vif{unit}-{name}", unit, 0, False, prefix, packet, 1, stage)
    else:
        for unit in (0, 1):
            for mode in range(4):
                for masked in (False, True):
                    for prefix in range(5):
                        name = f"vif{unit}-mode{mode}-mask{int(masked)}-prefix{prefix}"
                        seed = 0x10000000 + (unit << 20) + (mode << 12) + (int(masked) << 8)
                        payload = [seed + i for i in range(16)]
                        initial = header(mode, masked) + payload[:prefix * 4]
                        if prefix == 4:
                            initial += [0x10000000, 0, 0, 0]
                        add(name + "-begin", unit, mode, masked, prefix, initial, 1, "begin")
                        tail = payload[prefix * 4:] + [0x10000000, 0, 0, 0]
                        add(name + "-continue", unit, mode, masked, prefix, tail, 0, "continue")
    elf, layout = build(cases, inputs)
    # One own-driver instruction reads a reset selector from an unused
    # descriptor word. The common published-fixture driver stays exact.
    words = list(struct.unpack_from(f"<{layout['words']}I", elf, 0x100))
    matches = [i for i, word in enumerate(words) if word == ins(9, 0, 10, 1)]
    assert len(matches) == 1
    words[matches[0]] = ins(0x23, 8, 10, 52)
    struct.pack_into(f"<{len(words)}I", elf, 0x100, *words)
    for index, value in enumerate(resets):
        offset = 0x100 + TABLE - layout["entry"] + 64 * index + 52
        struct.pack_into("<I", elf, offset, value)
    layout["reset_selector_PC"] = layout["entry"] + 4 * matches[0]
    return elf, layout


def expected_mailbox(frozen, layout):
    """Expand verbatim original-core observations; no unpack model."""
    observations = frozen["observations"]
    if len(observations) != len(layout["cases"]):
        raise ValueError("VIF stream observation count differs")
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<4I", result, 0, DONE, 1, len(layout["cases"]), layout["words"])
    struct.pack_into("<I", result, 16, 0)
    for case, observation in zip(layout["cases"], observations):
        count = case["bytes_written"] // 4
        if not observation or case["name"] != observation[0] or len(observation) != count + 1:
            raise ValueError("VIF stream observation identity differs")
        values = [int(word, 16) for word in observation[1:]]
        struct.pack_into(f"<{count}I", result, case["offset"], *values)
    return bytes(result)
