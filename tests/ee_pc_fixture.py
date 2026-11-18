"""Own R5900 program for GPR/FPR/HI/LO/SA captures around one store."""
import hashlib
import struct
from synthetic import instruction as ins, make_elf


def fixture():
    words = []

    def emit(*ops):
        words.extend(ops)

    def literal(reg, value):
        emit(ins(15, 0, reg, value >> 16), ins(13, reg, reg, value))

    literal(16, 0x101000)
    for reg in range(32):
        emit(ins(0x31, 16, reg, 512 + reg * 4))  # LWC1
    emit((0x11 << 26) | (16 << 21) | (1 << 16) | 0x1a)  # MULA.S
    literal(10, 0x01000001)
    emit((0x11 << 26) | (6 << 21) | (10 << 16) | (31 << 11))  # CTC1
    for reg in range(1, 32):
        if reg != 16:
            emit(ins(0x1e, 16, reg, reg * 16))  # LQ
    emit((1 << 21) | 0x11, (2 << 21) | 0x13,
         (0x1c << 26) | (3 << 21) | 0x11,
         (0x1c << 26) | (4 << 21) | 0x13, 0x29)  # HI/LO, HI1/LO1, SA
    emit(ins(0x1e, 16, 16, 16 * 16))
    literal(8, 0x102000)
    emit(ins(0x2b, 8, 9, 0), ins(4, 0, 0, 2), 0, ins(0x2b, 8, 0, 8))
    before = 0x100000 + 4 * len(words)
    emit(ins(0x2b, 8, 10, 4))
    after = 0x100000 + 4 * len(words)
    literal(11, 0x45455043)
    emit(ins(0x2b, 8, 11, 12), ins(4, 0, 0, -1), 0)
    elf = make_elf()
    elf[0x100:] = bytes(len(elf) - 0x100)
    elf.extend(bytes(max(0, 0x4100 - len(elf))))
    struct.pack_into('<8I', elf, 52, 1, 0x100, 0x100000, 0x100000,
                     0x4000, 0x4000, 7, 16)
    struct.pack_into(f'<{len(words)}I', elf, 0x100, *words)
    seed = [[((reg + 1) * 0x01020304 + lane * 0x11111111) & 0xffffffff
             for lane in range(4)] for reg in range(32)]
    seed[0] = [0, 0, 0, 0]
    seed[9][0], seed[10][0] = 0x11223344, 0xaabbccdd
    for reg, row in enumerate(seed):
        struct.pack_into('<4I', elf, 0x1100 + reg * 16, *row)
    fprs = [0, 0x3f800000] + [0x3f800000 + i * 0x101 for i in range(2, 32)]
    struct.pack_into('<32I', elf, 0x1300, *fprs)
    struct.pack_into('<4I', elf, 0x2100, 0, 0x5a5a5a5a, 0xcafebabe, 0)
    return bytes(elf), {'entry': 0x100000, 'pre_store_pc': before,
                        'post_store_pc': after, 'mailbox': 0x102000,
                        'owned_range': [0x100000, 0x4000],
                        'ELF_sha256': hashlib.sha256(elf).hexdigest()}
