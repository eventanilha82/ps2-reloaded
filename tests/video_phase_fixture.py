"""Own EE program observing INTC, GS CSR and Timer0 during VBlank."""
import hashlib
import re
import struct

from synthetic import instruction as ins, make_elf
from video_timing_fixture import MODES

CASES = ('ntsc-i', 'ntsc-p', 'pal-i', 'pal-p', '480p')
DONE = 0x56424c4b
START = 0x102000
ROWS = 5
FIELDS = ('timer_start', 'csr_at_start', 'intc_at_start', 'timer_gs',
          'csr_at_gs', 'intc_at_gs', 'timer_end', 'intc_at_end')
SIZE = 32 + 4 * ROWS * len(FIELDS)


def program(mode):
    # s0 mailbox, s1 INTC_STAT, s2 GS_CSR (GS_IMR at +16), s3 TIMER0.
    # s4 next row, s5 remaining rows. s6..s7 acknowledge constants.
    code = [
        ins(15, 0, 16, 0x10), ins(13, 16, 16, 0x2000),
        ins(35, 16, 4, 4), ins(35, 16, 5, 8), ins(35, 16, 6, 12),
        ins(9, 0, 3, 2), 0x0c,  # SetGsCrt(interlace, mode, field).
        0x42000039,  # DI. Observe status directly without a BIOS IRQ handler.
        ins(15, 0, 16, 0x10), ins(13, 16, 16, 0x2000),
        ins(15, 0, 17, 0x1001), ins(9, 17, 17, -0x1000),
        ins(15, 0, 18, 0x1200), ins(13, 18, 18, 0x1000),
        ins(15, 0, 19, 0x1000),
        ins(9, 16, 20, 32), ins(9, 0, 21, ROWS),
        ins(9, 0, 22, 8), ins(9, 0, 23, 5),
        ins(43, 19, 0, 16), ins(43, 19, 0, 0),
        ins(9, 0, 9, 0x82), ins(43, 19, 9, 16),  # Start Timer 0, EE bus/256.
        ins(9, 0, 9, 0x7700), ins(63, 18, 9, 16),  # Enable GS VSINT alone.
        ins(63, 18, 22, 0), ins(9, 0, 9, 13), ins(43, 17, 9, 0),
    ]

    def poll(op, base, bit):
        code.extend((ins(op, base, 8, 0), ins(12, 8, 9, bit), ins(4, 9, 0, -3), 0))

    loop = len(code)
    poll(35, 17, 4)
    code += [ins(35, 19, 10, 0), ins(55, 18, 11, 0),
             ins(43, 20, 10, 0), ins(43, 20, 11, 4), ins(43, 20, 8, 8),
             ins(43, 17, 22, 0)]  # Drop a stale end from before the measured start.
    poll(55, 18, 8)
    code += [ins(35, 19, 10, 0), ins(35, 17, 11, 0),
             ins(43, 20, 10, 12), ins(43, 20, 8, 16), ins(43, 20, 11, 20),
             ins(63, 18, 22, 0), ins(43, 17, 23, 0)]
    poll(35, 17, 8)
    code += [ins(35, 19, 10, 0), ins(43, 20, 10, 24), ins(43, 20, 8, 28),
             ins(43, 17, 22, 0), ins(9, 20, 20, 32), ins(9, 21, 21, -1)]
    code += [ins(5, 21, 0, loop - len(code) - 1), 0,
             ins(15, 0, 9, DONE >> 16), ins(13, 9, 9, DONE & 0xffff), ins(43, 16, 9, 16),
             ins(4, 0, 0, -1), 0]
    text = struct.pack(f'<{len(code)}I', *code)
    elf = make_elf()
    elf[0x100:] = bytes(0x2000 + SIZE)
    struct.pack_into('<8I', elf, 52, 1, 0x100, 0x100000, 0x100000,
                     0x2000 + SIZE, 0x4000, 7, 16)
    elf[0x100:0x100 + len(text)] = text
    struct.pack_into('<4I', elf, 0x2100, *MODES[mode])
    return elf, hashlib.sha256(text).hexdigest()


def mailbox(data, mode):
    words = struct.unpack(f'<{SIZE // 4}I', data)
    if words[:8] != (*MODES[mode], DONE, 0, 0, 0):
        raise ValueError(f'{mode}: incomplete vertical blank mailbox')
    rows = []
    for off in range(8, len(words), len(FIELDS)):
        row = dict(zip(FIELDS, words[off:off + len(FIELDS)], strict=True))
        s, g, e = (row[f'timer_{phase}'] for phase in ('start', 'gs', 'end'))
        if (any(t > 0xffff for t in (s, g, e)) or not
                (row['intc_at_start'] & 4 and row['csr_at_gs'] & 8 and row['intc_at_end'] & 8)):
            raise ValueError(f'{mode}: invalid vertical blank observations {row}')
        row.update(start_to_gs_ticks=(g - s) & 0xffff,
                   start_to_end_ticks=(e - s) & 0xffff)
        rows.append(row)
    return dict(mailbox_sha256=hashlib.sha256(data).hexdigest(), rows=rows)


def native_log(data, mode, frames):
    stops = re.findall(r'\[ee\] stopped after (\d+) frames, (\d+) cycles: ([^\n]+)', data)
    if (len(stops) != 1 or int(stops[0][0]) != frames or stops[0][2] != 'frame limit reached' or
            any(x in data for x in ('no translated code', 'HOST_ERROR:', 'UNSUPPORTED_HOST_CALL:'))):
        raise ValueError(f'{mode}: missing intended finite stop or unexpected fallback/error')
    _, cycles, reason = stops[0]
    rows = re.findall(r'\[peek\] ([0-9a-fA-F]{8}):((?: [0-9a-fA-F]{8}){4})', data)
    by_address = {int(a, 16): tuple(int(word, 16) for word in r.split()) for a, r in rows}
    raw = b''.join(struct.pack('<4I', *by_address[a]) for a in range(START, START + SIZE, 16))
    return dict(frames=frames, cycles=int(cycles), stop=reason, **mailbox(raw, mode))
