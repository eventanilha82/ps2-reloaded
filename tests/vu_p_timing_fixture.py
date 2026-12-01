"""Synthetic VU1 programs that expose P across pipeline and dispatch boundaries."""
import struct

from dma_fixture import SLOT_BYTES, build
from ee_fixture import DONE

NOP = 0x80000030
UPPER_NOP = 0x000002FF
WAITP = 0x800007BF
ESQRT = 0x80000FBC  # VF01.x, with the selected lane in bits 21–22.
STORE = 0x03E01022  # SQ.xyzw VF02, 0x22(VI00)
COPY_TARGET = 0x80220BFD  # MFIR.w VF02, VI01
DYNAMIC_LAUNCHES = 30


def mfp(lane):
    return 0x8002067C | ((8 >> lane) << 21)


def program(words, end_position):
    result = []
    for position, word in enumerate(words):
        upper = UPPER_NOP | (0x40000000 if position == end_position else 0)
        result.extend((word, upper))
    return result


def fixture():
    start = [0x01E10000, ESQRT, WAITP, mfp(0)]  # VF01 qword 0 and a visible P=2.
    produce = ESQRT | (1 << 21)
    next_producer = ESQRT | (2 << 21)
    cases = [
        ("waitp", [produce, WAITP, mfp(1), mfp(2), mfp(3)]),
        ("early-read", [produce, mfp(1), WAITP, mfp(2), mfp(3)]),
        ("successive-producers", [produce, next_producer, mfp(1), WAITP, mfp(2), mfp(3)]),
        ("natural-completion", [produce, *[NOP] * 7, mfp(1), *[NOP] * 16, mfp(2), mfp(3)]),
        ("latency-boundary", [produce, *[NOP] * 10, mfp(1), mfp(2), mfp(3)]),
    ]
    branch = [0x10010010, produce, 0x48000800, NOP]  # VI01=16, JR VI01, delay slot.
    cases.append(("dynamic-handoff", [*branch, *[NOP] * (16 - len(start) - len(branch)),
                                      mfp(1), WAITP, mfp(2), COPY_TARGET]))
    programs = []
    for name, body in cases:
        words = [*start, *body, STORE, NOP, NOP]
        # Five calls precede the JR case. The branch and target are separate
        # calls, so call 64 is the final branch and its result is observable.
        launches = [0x14000000] * (DYNAMIC_LAUNCHES if name == "dynamic-handoff" else 1)
        programs.append((name, program(words, len(words) - 2), launches))
    words = [*start, produce, NOP, mfp(1), WAITP, mfp(2), mfp(3), STORE, NOP, NOP]
    resumed = program(words, len(words) - 2)
    resumed[2 * (len(start)) + 1] |= 0x40000000  # End on the producer, then resume after the delay slot.
    programs.append(("end-and-mscnt", resumed, [0x14000000, 0x17000000]))

    inputs, rows = [], []
    data = (0x40800000, 0x41100000, 0x41800000, 0x41C80000)
    for index, (name, microcode, launches) in enumerate(programs):
        packet = [0x01000101, 0x6C010000, *data, 0x4A000000 | ((len(microcode) // 2) << 16),
                  *microcode, *launches, 0x10000000]
        packet += [0] * (-len(packet) % 4)
        reads = [(0x1100C220 + lane * 4, 0xFFFFFFFF) for lane in range(4)]
        inputs.append((1, 0x10003C00, 0x1100C000, [packet], reads, 1024, 0xCCCCCCCC))
        rows.append({"name": name, "offset": 0x40 + index * SLOT_BYTES, "bytes_written": 20})
    return build(rows, inputs, read_base=0x160000)


def expected_mailbox(frozen, layout):
    result = bytearray(b"\xA5" * layout["bytes"])
    struct.pack_into("<5I", result, 0, DONE, 1, len(layout["cases"]), layout["words"], 0)
    for case in layout["cases"]:
        words = [int(word, 16) for word in frozen["observations"][case["name"]]]
        struct.pack_into("<5I", result, case["offset"], 0, *words)
    return bytes(result)
