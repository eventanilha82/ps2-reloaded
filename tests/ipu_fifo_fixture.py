"""Exercise IPU input FIFO, a delayed FDEC and command-register reads on the EE."""

import struct

from ee_fixture import DONE, ENTRY
from synthetic import instruction as ins, make_elf


DATA = 0x102000
MAILBOX = 0x103000
WORDS = (
    (0x10203040, 0x50607080, 0x90A0B0C0, 0x000001B7),
    (0x12345678, 0x9ABCDEF0, 0xA5A55A5A, 0x40000001),
    (0x89ABCDEF, 0x01020304, 0x11121314, 0x21222324),
)


def fixture(*, command_reads=False):
    code, cases = [], []
    ipu, fifo, dma, data, mailbox, tmp, qword, loop, global_dma = range(8, 17)

    def literal(reg, value):
        code.extend((ins(0x0F, 0, reg, value >> 16), ins(0x0D, reg, reg, value)))

    def store(base, offset, value):
        literal(tmp, value)
        code.append(ins(0x2B, base, tmp, offset))

    def settle():
        code.extend((ins(0x09, 0, loop, 512), ins(0x09, loop, loop, -1), ins(0x05, loop, 0, -2), 0))

    def prepare(bit):
        store(ipu, 0x10, 0x40000000)
        store(ipu, 0, bit)
        settle()

    def push(index):
        code.extend((ins(0x1E, data, qword, 16 * index), ins(0x1F, fifo, qword, 0)))
        settle()

    def fdec(skip=0):
        store(ipu, 0, 0x40000000 | skip)
        settle()

    def sample(name, *, command=False, transfer=False):
        offset = 0x40 + len(cases) * 0x20
        regs = [(ipu, 0x10, "ctrl"), (ipu, 0x20, "bp")]
        if command:
            regs.extend(((ipu, 4, "busy"), (ipu, 0, "data")))
        if transfer:
            regs.extend(((ipu, 0x30, "top"), (dma, 0, "chcr"), (dma, 0x20, "qwc")))
        for index, (base, register, _) in enumerate(regs):
            code.extend((ins(0x23, base, tmp, register), ins(0x2B, mailbox, tmp, offset + index * 4)))
        cases.append({"name": name, "offset": offset, "bytes_written": 4 * len(regs),
                      "fields": [field for _, _, field in regs]})

    def sample_command(name, *, wide=False):
        offset = 0x40 + len(cases) * 0x20
        load, save = (0x37, 0x3F) if wide else (0x23, 0x2B)
        code.extend((ins(load, ipu, tmp, 0), ins(save, mailbox, tmp, offset)))
        fields = ["data", "data_high"] if wide else ["data"]
        for address, field in ((0x10, "ctrl"), (0x20, "bp"), (4, "busy")):
            at = offset + len(fields) * 4
            code.extend((ins(0x23, ipu, tmp, address), ins(0x2B, mailbox, tmp, at)))
            fields.append(field)
        cases.append({"name": name, "offset": offset, "bytes_written": 4 * len(fields), "fields": fields})

    for reg, address in ((ipu, 0x10002000), (fifo, 0x10007010), (dma, 0x1000B400),
                         (data, DATA), (mailbox, MAILBOX), (global_dma, 0x1000E000)):
        literal(reg, address)
    store(global_dma, 0, 1)

    prepare(0)
    push(0)
    sample("queued-aligned")
    fdec()
    sample("prefetched-aligned", command=True)

    prepare(96)
    sample("empty-with-bit-offset")
    push(0)
    sample("queued-with-bit-offset")
    fdec()
    sample("prefetched-at-96", command=True)
    fdec(32)
    sample("crossed-and-waiting", command=True)
    store(dma, 0x10, DATA + 16)
    store(dma, 0x20, 1)
    store(dma, 0, 0x101)
    settle()
    sample("dma-resumes-at-zero", command=True, transfer=True)

    prepare(113)
    push(0)
    fdec()
    sample("waiting-with-partial-qword", command=True)
    push(1)
    sample("cpu-resumes-cross-qword", command=True)

    prepare(113)
    for index in range(len(WORDS)):
        push(index)
    fdec()
    sample("two-prefetched-one-queued", command=True)
    fdec(15)
    sample("advance-retains-the-second", command=True)
    fdec(63)
    sample("peek-within-current-qword", command=True)
    prepare(8)
    sample("clear-discards-queue-and-prefetch")

    prepare(0)
    fdec(8)
    sample("empty-skip-waiting", command=True)
    push(0)
    sample("empty-skip-resumed", command=True)

    prepare(96)
    fdec(32)
    sample("empty-cross-waiting", command=True)
    push(1)
    sample("empty-cross-one-qword", command=True)

    if command_reads:
        prepare(0)
        push(0)
        sample("cmd-aligned-before-read")
        sample_command("cmd32-aligned")
        sample_command("cmd32-repeat")
        push(1)
        sample_command("cmd32-aligned-with-next-queued")

        prepare(112)
        push(0)
        sample("cmd-cross-before-read")
        sample_command("cmd32-incomplete")
        push(1)
        sample_command("cmd32-crossed")
        sample_command("cmd64-repeat-after-cross", wide=True)

        prepare(112)
        push(0)
        sample_command("cmd64-incomplete", wide=True)
        push(1)
        sample_command("cmd64-crossed", wide=True)

        prepare(0)
        push(0)
        sample_command("cmd32-latch-before-clear")
        store(ipu, 0, 0)
        settle()
        sample_command("cmd32-latch-after-bclr")
        store(ipu, 0x10, 0x40000000)
        settle()
        sample_command("cmd32-latch-after-reset")

    store(mailbox, 0, DONE)
    code.extend((ins(0x04, 0, 0, -1), 0))
    length = 0x40 + 0x20 * len(cases)
    size = MAILBOX - ENTRY + length
    elf = make_elf()[:0x100] + bytes(size)
    struct.pack_into("<8I", elf, 52, 1, 0x100, ENTRY, ENTRY, size, size, 7, 16)
    assert len(code) * 4 < DATA - ENTRY
    struct.pack_into(f"<{len(code)}I", elf, 0x100, *code)
    for index, words in enumerate(WORDS):
        struct.pack_into(">4I", elf, 0x100 + DATA - ENTRY + 16 * index, *words)
    at = 0x100 + MAILBOX - ENTRY
    elf[at:at + length] = b"\xA5" * length
    struct.pack_into("<4I", elf, at, 0, 1, len(cases), len(code))
    return elf, {"entry": ENTRY, "mailbox": MAILBOX, "bytes": length, "done": DONE,
                 "words": len(code), "cases": cases}


def command_data_fixture():
    return fixture(command_reads=True)
