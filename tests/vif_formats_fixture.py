"""Own VIF format/cycle/continuation inputs; no model of unpacked values."""
import hashlib
import struct

from dma_fixture import build, TABLE, SLOT_BYTES
from synthetic import instruction as ins
from vif_fixture import UNPACK_INPUTS
from vif_stream_fixture import expected_mailbox

STREAMS_PER_BATCH = 80
CYCLES = ((4, 4), (4, 2), (2, 4), (0, 4), (4, 0))
NUM = 8
VALUES = {
    8: [0x80, 0x7F, 0xFF, 1, 0, 0x55, 0xAA, 0x81],
    16: [0x8000, 0x7FFF, 0xFFFF, 1, 0, 0x1234, 0xCDEF, 0x8081],
    32: [0x80000001, 0x7FFFFFFF, 0xFFFFFFFF, 1, 0, 0x12345678,
         0xABCDEF01, 0x80818283],
}


def cases():
    """Order all inputs by name digest, before consulting any observations."""
    result = []
    for unit in (0, 1):
        for form, op, unsigned, _ in UNPACK_INPUTS:
            vn, vl = (op >> 2) & 3, op & 3
            bits = 16 if op == 0x6F else (32, 16, 8, 16)[vl]
            components = 1 if op == 0x6F else vn + 1
            for cl, wl_raw in CYCLES:
                wl = wl_raw or 256
                # This sizes input packets; it never predicts a VU/ROW value.
                consumed = ((NUM // wl) * cl + min(NUM % wl, cl)
                            if wl > cl else NUM)
                source_bytes = (consumed * components * bits + 7) // 8
                payload_words = (source_bytes + 3) // 4
                qwords = (payload_words + 3) // 4
                prefixes = sorted({0, min(1, qwords), max(qwords - 1, 0), qwords})
                for mode in range(4):
                    for masked in (False, True):
                        for prefix in prefixes:
                            name = (f"vif{unit}-{form}-cycle{cl}-{wl_raw}"
                                    f"-mode{mode}-mask{int(masked)}-prefix{prefix}")
                            result.append({
                                "name": name, "unit": unit, "format": form,
                                "op": op, "unsigned": unsigned, "components": components,
                                "bits": bits, "cl": cl, "wl": wl_raw, "mode": mode,
                                "masked": masked, "prefix_qwords": prefix,
                                "source_vectors": consumed, "payload_words": payload_words,
                                "payload_qwords": qwords,
                            })
    return sorted(result, key=lambda case: hashlib.sha256(case["name"].encode()).digest())


def fixture(batch=0):
    """Default is the frozen diagnostic; other batches need their own captures."""
    all_cases = cases()
    count = (len(all_cases) + STREAMS_PER_BATCH - 1) // STREAMS_PER_BATCH
    if not 0 <= batch < count:
        raise ValueError("Invalid own VIF batch")
    selected = all_cases[batch * STREAMS_PER_BATCH:(batch + 1) * STREAMS_PER_BATCH]
    meaningful = len(selected)
    while len(selected) < STREAMS_PER_BATCH:
        copy = dict(all_cases[len(selected)])
        copy["name"] += "-padding" + str(len(selected))
        copy["padding"] = True
        selected.append(copy)
    observations, inputs, resets = [], [], []
    for spec in selected:
        unit = spec["unit"]
        vif, vu = 0x10003800 + unit * 0x400, 0x11004000 + unit * 0x8000
        bits, values = spec["bits"], VALUES[spec["bits"]]
        raw = b"".join(values[i % len(values)].to_bytes(bits // 8, "little")
                       for i in range(spec["source_vectors"] * spec["components"]))
        raw += bytes((-len(raw)) % 4)
        payload = list(struct.unpack(f"<{len(raw) // 4}I", raw))
        assert len(payload) == spec["payload_words"]
        command = ((spec["op"] << 24) | (int(spec["masked"]) << 28) | (NUM << 16)
                   | (int(spec["unsigned"]) << 14))
        header = [
            0, 0, 0x01000000 | (spec["wl"] << 8) | spec["cl"],
            0x30000000, 0x10203040, 0x7FFFFFF0, 0x80000010, 0xF0E0D0C0,
            0x31000000, 0x11111111, 0x22222222, 0x33333333, 0x44444444,
            0x20000000, 0xE4E4E4E4, 0x05000000 | spec["mode"], 0, 0, 0, command,
        ]
        consumed = min(len(payload), spec["prefix_qwords"] * 4)
        initial = header + payload[:consumed]
        if spec["prefix_qwords"] == spec["payload_qwords"]:
            initial += [0x10000000]
            initial += [0] * ((-len(initial)) % 4)
        tail = payload[consumed:] + [0x10000000]
        tail += [0] * ((-len(tail)) % 4)
        assert len(initial) % 4 == len(tail) % 4 == 0
        reads = [(vif, 3), (vif + 0x60, 0xFFFFFFFF), (vif + 0x80, 0xFFFFFFFF)]
        reads += [(vif + 0x100 + j * 16, 0xFFFFFFFF) for j in range(4)]
        reads += [(vu + j * 4, 0xFFFFFFFF) for j in range(64)]
        for stage, packet, reset in [("begin", initial, 1), ("continue", tail, 0)]:
            index = len(observations)
            case = {**spec, "name": spec["name"] + "-" + stage, "stage": stage,
                    "offset": 0x40 + index * SLOT_BYTES,
                    "bytes_written": 4 * (1 + len(reads))}
            assert case["bytes_written"] == SLOT_BYTES
            observations.append(case)
            inputs.append((unit, vif, vu if reset else vu + 0x800, [packet], reads,
                           64 if reset else 1, 0xDEADC0DE))
            resets.append(reset)
    elf, layout = build(observations, inputs)
    words = list(struct.unpack_from(f"<{layout['words']}I", elf, 0x100))
    positions = [i for i, word in enumerate(words) if word == ins(9, 0, 10, 1)]
    assert len(positions) == 1
    words[positions[0]] = ins(0x23, 8, 10, 52)
    struct.pack_into(f"<{len(words)}I", elf, 0x100, *words)
    for index, value in enumerate(resets):
        struct.pack_into("<I", elf, 0x100 + TABLE - layout["entry"] + index * 64 + 52, value)
    # The common table driver fills every slot here; a separate tail guard
    # detects an observation count/size overrun instead of vacuously passing.
    elf.extend(b"\xA5" * 64)
    image_size = len(elf) - 0x100
    struct.pack_into("<8I", elf, 52, 1, 0x100, layout["entry"], layout["entry"],
                     image_size, image_size, 7, 16)
    layout.update(batch=batch, batches=count, meaningful_streams=meaningful,
                  all_meaningful_streams=len(all_cases), tail_guard_bytes=64,
                  bytes=layout["bytes"] + 64,
                  reset_selector_PC=layout["entry"] + positions[0] * 4)
    return elf, layout
