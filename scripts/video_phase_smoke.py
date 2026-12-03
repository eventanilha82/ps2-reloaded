#!/usr/bin/env python3
"""Check guest EE/GS vertical blank phases and a pending event across save/load."""
import argparse
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import struct
import sys
from tempfile import TemporaryDirectory
import time

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / 'tests'))
from ee_reference_smoke import bounded
from video_phase_fixture import CASES, SIZE, START, native_log, program
from video_timing_smoke import build_timing_fixture, sha


def verify_phases(mode, rows, reference):
    previous_field = None
    for row, expected in zip(rows[1:], reference[1:], strict=True):
        for key in ('start_to_gs_ticks', 'start_to_end_ticks'):
            if abs(row[key] - expected[key]) > 1:
                raise ValueError(f'{mode}: {key}: observed {row[key]}, reference {expected[key]}')
        if (row['csr_at_start'] & 8 or row['csr_at_gs'] & 8 != 8 or
                [row[k] & 13 for k in ('intc_at_start', 'intc_at_gs', 'intc_at_end')] != [4, 5, 8]):
            raise ValueError(f'{mode}: EE and GS IRQ order differs {row}')
        first, field = (row[k] & 0x2000 for k in ('csr_at_start', 'csr_at_gs'))
        expected_field = first ^ 0x2000 if mode.endswith('-i') else 0x2000
        if field != expected_field or (previous_field is not None and first != previous_field):
            raise ValueError(f'{mode}: GS field phase differs {row}')
        if not mode.endswith('-i') and first != 0x2000:
            raise ValueError(f'{mode}: progressive GS field should remain set')
        previous_field = field


def pending_phase(path):
    with path.open('rb') as stream:
        if stream.read(20) != struct.pack('<8sI8s', b'PS2STATE', 44, b'ee'):
            raise ValueError('Wrong ordinary phase snapshot family')
        # After the 1440-byte EE CPU record, RAM, scratchpad, and four clocks,
        # the bool PAL setting is followed by the serialized event vector.
        stream.seek(20 + 1440 + (32 << 20) + (16 << 10) + 32)
        _, count = struct.unpack('<BI', stream.read(5))
        if not 2 <= count < 100:
            raise ValueError('Invalid EE event vector in the own snapshot')
        events = list(struct.iter_unpack('<iQ', stream.read(12 * count)))
        if stream.read(8) != b'eekern\0\0':
            raise ValueError('Unexpected EE event boundary in the own snapshot')
    gs = [when for event, when in events if event == -1]
    end = [when for event, when in events if event == 1]
    if len(gs) != 1 or len(end) != 1 or gs[0] >= end[0]:
        raise ValueError('Seed must precede both GS phase and EE vertical blank end')
    return {'gs_deadline': gs[0], 'end_deadline': end[0], 'seed_sha256': sha(path)}


def prove(args, work, scratch, reference):
    env = dict(os.environ)
    env = {key: value for key, value in env.items() if not key.startswith(('PS2_', 'SDL_'))}
    (scratch / 'home').mkdir()
    env.update(HOME=str(scratch / 'home'), TMPDIR=str(scratch), LC_ALL='C',
               XDG_CACHE_HOME=str(scratch / 'home/cache'), REA_NO_FETCH='1',
               PS2_GS='off', PS2_PEEK=f'{START:x},{SIZE:x}', SDL_AUDIODRIVER='dummy')
    inputs = {mode: program(mode) for mode in CASES}
    iso, receipt, compiled = build_timing_fixture(args.cli, work, scratch, env, 'Own vertical blank phase fixture',
                                                  inputs['ntsc-i'][0])
    runner = Path(receipt['runner'])
    runner_sha = receipt['executable_sha256']

    frames = 12

    def run(mode, label, *extra):
        data, code = inputs[mode]
        frozen = reference['cases'][mode]
        if (sha256(data).hexdigest() != frozen['elf_sha256'] or code != frozen['code_sha256'] or
                data[:0x2100] != compiled[:0x2100] or data[0x2110:] != compiled[0x2110:]):
            raise ValueError('Fixture or compiled code changed; recapture the reference')
        path = scratch / (mode + '.elf')
        path.write_bytes(data)
        bounded([str(runner), str(path), '--frames', str(frames), *extra], work, env, label, 35, cwd=scratch)
        log = (work / (label + '.stderr')).read_text() + (work / (label + '.stdout')).read_text()
        process = json.loads((work / (label + '-process.json')).read_text())
        if not process['reaped'] or not process['group_absent'] or process['forced_kill']:
            raise ValueError('Vertical blank fixture process group did not close')
        observed = native_log(log, mode, frames)
        for engine in ('recompiler', 'interpreter'):
            verify_phases(mode, observed['rows'], frozen[engine]['rows'])
        return dict(observed, load_lines=re.findall(r'\[state\] loaded frame \d+', log))

    seed = scratch / 'pending.state'
    report = {mode: run(mode, mode, *(['--save-state', f'3:{seed}'] if mode == 'ntsc-i' else []))
              for mode in CASES}
    phases = pending_phase(seed)
    restored = run('ntsc-i', 'ntsc-i-restored', '--load-state', str(seed))
    if (restored.pop('load_lines') != ['[state] loaded frame 3'] or
            any(restored[k] != report['ntsc-i'][k] for k in restored)):
        raise ValueError('Save/load with the GS phase pending changed the finite guest observation')
    if sha(runner) != runner_sha or sha(iso) != receipt['iso_sha256']:
        raise ValueError('Own runner or disc changed during vertical blank proof')
    return {'runner_sha256': runner_sha, 'runs': report, 'pending_phase': phases,
            'resumed_at_frame': 3, 'cycles_and_mailbox_equal': True}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cli', type=Path, default=ROOT / 'target/debug/ps2-reloaded')
    parser.add_argument('--work', type=Path, default=ROOT / '.work/video-phase' / str(time.time_ns()))
    args = parser.parse_args()
    path = ROOT / 'tests/fixtures/video-phase-reference.json'
    reference = json.loads(path.read_text())
    if (reference['format'] != 1 or reference['kind'] != 'unmodified-reference-core-run' or
            reference['timer0_ee_cycles_per_tick'] != 512 or reference['warmup_rows'] != 1 or
            set(reference['cases']) != set(CASES)):
        raise ValueError('Unknown independent vertical blank evidence')
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    with TemporaryDirectory(prefix='video-phase-') as temp:
        report = prove(args, work, Path(temp).resolve(), reference)
    report['reference_sha256'] = sha(path)
    (work / 'result.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'work': str(work), 'modes': len(report['runs']),
                      'restored_pending_phase': report['cycles_and_mailbox_equal']}))


if __name__ == '__main__':
    main()
