"""Own bounded normal-DMA prefixes; independent STAT/NUM/CODE observations."""
import struct
from dma_fixture import build, SLOT_BYTES
from ee_fixture import DONE


def fixture():
    cases, inputs = [], []
    for unit in (0, 1):
        vif = 0x10003800 + unit * 0x400
        vu = 0x11004000 + unit * 0x8000
        for mode in range(4):
            for masked in (False, True):
                for prefix in range(5):
                    name = f"vif{unit}-mode{mode}-mask{int(masked)}-prefix{prefix}"
                    packet = [
                        0, 0, 0x01000404, 0x30000000, 4096, 4096, 4096, 4096,
                        0x20000000, 0x40100401 if masked else 0, 0x05000000 | mode,
                        0x6C040000 | (0x10000000 if masked else 0),
                    ]
                    packet += list(range(prefix * 4))
                    if prefix == 4:
                        packet += [0x10000000, 0, 0, 0]  # FLUSHE, then padding.
                    # VIF registers only; deferred VU writes are outside this oracle.
                    reads = [(vif, 3), (vif + 0x60, 0xFFFFFFFF),
                             (vif + 0x80, 0xFFFFFFFF)]
                    cases.append({
                        "name": name, "unit": unit, "mode": mode, "masked": masked,
                        "received_payload_qwords": prefix,
                        "offset": 0x40 + len(cases) * SLOT_BYTES,
                        "bytes_written": 4 * (1 + len(reads)),
                    })
                    inputs.append((unit, vif, vu, [packet], reads, 16, 0xFFFFFFFF))
    return build(cases, inputs)


def expected_mailbox(frozen, layout):
    """Expand frozen original-core observations without a VIF model."""
    observations = frozen["observations"]
    if len(observations) != len(layout["cases"]):
        raise ValueError("VIF partial observation count differs")
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<4I", result, 0, DONE, 1, len(layout["cases"]), layout["words"])
    struct.pack_into("<I", result, 16, 0)
    for case, observation in zip(layout["cases"], observations):
        if case["name"] != observation[0] or len(observation) != 5:
            raise ValueError("VIF partial observation identity differs")
        values = [int(word, 16) for word in observation[1:]]
        if len(values) * 4 != case["bytes_written"]:
            raise ValueError("VIF partial observation size differs")
        struct.pack_into("<4I", result, case["offset"], *values)
    return bytes(result)
