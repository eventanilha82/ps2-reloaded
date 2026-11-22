#!/usr/bin/env python3
"""Real public CLI option effects on the owned direct-ISO AOT/GS program."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import signal
import struct
import subprocess
import sys
import threading
import time

sys.dont_write_bytecode = True
OWN_ISO = 'f027d07811bcae630216a6ff399302bf68db8c44090b31c7ca11ca1681e99f0f'


def sha(path):
    with Path(path).open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def finish_observed_native(observer):
    """Bound failure cleanup of the observed owned child; never make it pass."""
    def remaining():
        alive = {}
        for label, operation, identifier in (('PID', os.kill, observer['pid']),
                ('PGID', os.killpg, observer['pgid'])):
            try:
                operation(identifier, 0)
                alive[label] = True
            except ProcessLookupError:
                alive[label] = False
        return alive

    initial = remaining()
    signals = []
    current = initial
    if any(initial.values()):
        owned_group = observer['pgid'] in (observer['pid'], observer['CLI_pid'])
        operation = os.killpg if owned_group else os.kill
        identifier = observer['pgid'] if owned_group else observer['pid']
        for requested, grace in ((signal.SIGTERM, 2), (signal.SIGKILL, 2)):
            try:
                operation(identifier, requested)
                signals.append(requested.name)
            except ProcessLookupError:
                pass
            deadline = time.monotonic() + grace
            while any(current.values()) and time.monotonic() < deadline:
                time.sleep(0.02)
                current = remaining()
            current = remaining()
            if not any(current.values()):
                break
    return {'needed': any(initial.values()), 'initial': initial, 'signals': signals,
            'final': current, 'complete': not any(current.values())}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument('--cli', type=Path, required=True)
    parser.add_argument('--state', type=Path, required=True, help='State from the owned gs_iso_smoke program')
    parser.add_argument('--game', required=True)
    parser.add_argument('--source-archive', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True, help='New owned output directory')
    args = parser.parse_args()
    if sys.platform not in ('darwin', 'linux'):
        parser.error('This process-observation proof requires native macOS or Linux')
    project, state, cli = args.project.resolve(), args.state.resolve(), args.cli.resolve()
    sys.path[:0] = [str(project / 'scripts'), str(project / 'tests')]
    from ee_reference_smoke import bounded
    from gs_smoke import interrupted
    signal.signal(signal.SIGTERM, interrupted)
    from boot_identity_fixture import read_ram
    from native_gs_iso_fixture import COLOR, PIXEL_MAILBOX, VU_MAILBOX, VU_VALUE
    selected = state / 'games' / args.game / 'build-gs.json'
    build = json.loads(selected.read_text())['build']
    iso = Path(build['source'])
    if build['iso_sha256'] != OWN_ISO or sha(iso) != OWN_ISO:
        raise ValueError('This forced-timeout proof only accepts the owned GS ISO fixture')
    artifact = Path(build['runner']).parent
    origin = artifact / 'origin.json'
    original = json.loads(origin.read_text())
    archive = args.source_archive.resolve()
    recipe = json.loads((project / 'native/gs_wgpu/source.json').read_text())
    if sha(archive) != recipe['archive_sha256']:
        raise ValueError('GS archive differs from the pinned original source')
    if original['format'] != 2 or original['aot_source']['kind'] != 'direct-iso':
        raise ValueError('This proof needs the actual direct-ISO artifact')
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    environment = {k: v for k, v in os.environ.items()
                   if not k.startswith(('PS2_', 'SDL_', 'DYLD_', 'LD_', 'VK_', 'MESA_'))
                   and k != 'PS2RECOMP_PROJECT'}
    environment.update(REA_NO_FETCH='1', PYTHONDONTWRITEBYTECODE='1',
                       SDL_AUDIODRIVER='dummy', PS2_GS='off', PS2_VU_JIT='0')
    if sys.platform == 'linux':
        icds = list(Path('/usr/share/vulkan/icd.d').glob('lvp_icd.*.json'))
        if len(icds) != 1:
            raise ValueError('A unique installed software Vulkan ICD is required')
        environment['VK_ICD_FILENAMES'] = str(icds[0])
    command = [str(cli), '--project', str(project), '--state-dir', str(state)]
    caches = {'runner': Path(build['runner']), 'ELF': Path(build['elf']), 'origin': origin,
              'receipt': selected, 'AOT': Path(build['build_log']).parent / 'build' / ('native-' + args.game) / 'libps2game.a'}
    frozen = {name: (sha(p), p.stat().st_mtime_ns) for name, p in caches.items()}
    iso_frozen = sha(iso), iso.stat().st_mtime_ns
    processes = []

    def preserve():
        if frozen != {name: (sha(p), p.stat().st_mtime_ns) for name, p in caches.items()}:
            raise RuntimeError('Public CLI controls changed selected cached artifacts')
        if iso_frozen != (sha(iso), iso.stat().st_mtime_ns):
            raise RuntimeError('Own ISO changed')

    def run(label, argv, *, expected=0, extra=None, seconds=40):
        failure = None
        started = time.monotonic()
        try:
            output = bounded(argv, work, {**environment, **(extra or {})}, label, seconds, cwd=work)
        except RuntimeError as error:
            failure = error
            output = (work / (label + '.stdout')).read_text()
        process = json.loads((work / (label + '-process.json')).read_text())
        if (process['exit'] != expected or process['reaped'] is not True or
                process['group_absent'] is not True or process['forced_kill'] is not False):
            raise RuntimeError('Unexpected CLI status or process ownership: ' + label) from failure
        processes.append({'name': label, 'expected_exit': expected, **process})
        (work / 'processes.json').write_text(json.dumps(processes, indent=2) + '\n')
        preserve()
        return output, (work / (label + '.stderr')).read_text(), time.monotonic() - started

    # Explicit project overrides the environment; the environment resolves the
    # project when cwd is a separate directory and no --project is supplied.
    diagnostic = work / 'inspect-state-must-remain-absent'
    environmental = [str(cli), '--state-dir', str(diagnostic), 'inspect', str(iso)]
    info, _, _ = run('project-environment', environmental, extra={'PS2RECOMP_PROJECT': str(project)})
    if json.loads(info)['game_id'] != args.game or diagnostic.exists():
        raise RuntimeError('Project environment selection wrote state or selected another ISO')
    info, _, _ = run('project-explicit-precedence', [str(cli), '--project', str(project),
        '--state-dir', str(diagnostic), 'inspect', str(iso)],
        extra={'PS2RECOMP_PROJECT': str(work / 'absent-project')})
    if json.loads(info)['game_id'] != args.game or diagnostic.exists() or (work / 'absent-project').exists():
        raise RuntimeError('Explicit project did not override the environment read-only')

    def runtime_log(output, selected_state=state):
        path = Path(output.split('Process exited. Log: ', 1)[1].strip())
        if not path.is_relative_to(selected_state / 'logs'):
            raise RuntimeError('Run log escaped selected state')
        text = path.read_text()
        values = re.findall(r'^\[ee\] stopped after (\d+) frames, (\d+) cycles: (.+)$', text, re.M)
        if len(values) != 1 or values[0][2] != 'frame limit reached':
            raise RuntimeError('Run did not stop for the requested frame limit')
        return text, values[0]

    runs = []
    for label, frames, scale, ambient in [('default-scale', 1, None, '8'),
            ('explicit-1x', 5, 1, '3'), ('explicit-3x', 8, 3, '2'), ('explicit-8x', 8, 8, '1')]:
        argv = [*command, 'run', args.game, '--native-gs', '--headless', '--frames', str(frames), '--timeout', '30']
        effective = scale or 1
        if scale is not None:
            argv += ['--scale', str(scale)]
        dump = work / 'owned-mailbox.ram'
        output, _, _ = run(label, argv, extra={'PS2_SCALE': ambient, 'PS2_DUMP': str(dump)})
        text, stopped = runtime_log(output)
        expected = f'[gpu] internal scale: requested={effective} effective={effective} backend=GS/{original["backend"]}'
        if int(stopped[0]) != frames or expected not in text or '[aot] vu1_interpreted_calls=0' not in text:
            raise RuntimeError('Actual frames, scale or VU-AOT coverage differ')
        boot = read_ram(dump, 'SMOK_000.00')
        with dump.open('rb') as source:
            source.seek(PIXEL_MAILBOX)
            pixels = list(struct.unpack('<4I', source.read(16)))
            source.seek(VU_MAILBOX)
            vu = struct.unpack('<I', source.read(4))[0]
        if pixels != [COLOR] * 4 or vu != VU_VALUE:
            raise RuntimeError('CLI control changed literal own GS/VU results')
        dump.unlink()  # Only this freshly generated own output.
        runs.append({'name': label, 'frames': frames, 'cycles': int(stopped[1]), 'scale': effective,
                     'ambient_scale': ambient, 'boot': boot, 'FIFO': pixels, 'VU': vu, 'VU_interpreted_calls': 0})

    previous_logs = set((state / 'logs').iterdir())
    invalid = [('headless-without-frames', ['--headless'], 'Headless runs need --frames'),
               ('zero-frames', ['--headless', '--frames', '0'], 'Frame and time limits must be positive'),
               ('zero-timeout', ['--headless', '--frames', '1', '--timeout', '0'], 'Frame and time limits must be positive')]
    for label, flags, reason in invalid:
        _, errors, _ = run(label, [*command, 'run', args.game, '--native-gs', *flags], expected=1)
        if reason not in errors or set((state / 'logs').iterdir()) != previous_logs:
            raise RuntimeError('Invalid run bounds launched a runner or changed logs')

    rejected = work / 'rejected-discovery-state'
    bounds = [('zero-discovery-frames', '0', '3'), ('zero-rounds', '2', '0'), ('too-many-rounds', '2', '33')]
    for label, frames, rounds in bounds:
        _, errors, _ = run(label, [str(cli), '--project', str(project), '--state-dir', str(rejected),
            'build-gs', 'auto', str(archive), '--iso', str(iso), '--frames', frames, '--rounds', rounds], expected=1)
        if 'Exploration needs positive frames and 1–32 rounds' not in errors or rejected.exists():
            raise RuntimeError('Invalid discovery bounds prepared state or lacked a clear refusal')

    # The same source has one dynamic EE entry before its VU upload. One
    # exploration round discovers EE but cannot record that later VU program.
    # The original pipeline's final compile still emits EE; a later run must
    # therefore exercise the original interpreter exactly once for the VU.
    limited_state = work / 'one-round-state'
    limited_cli = [str(cli), '--project', str(project), '--state-dir', str(limited_state)]
    output, _, _ = run('one-round-build', [*limited_cli, 'build-gs', 'auto', str(archive),
        '--iso', str(iso), '--frames', '2', '--rounds', '1', '--spu2', original['spu2']], seconds=900)
    limited = json.loads(output)['build']
    limited_origin_path = Path(limited['runner']).parent / 'origin.json'
    limited_origin = json.loads(limited_origin_path.read_text())
    discovery = limited_origin['aot_source']
    complete = original['aot_source']
    limited_rounds = re.findall(r'^round (\d+):', Path(limited['build_log']).read_text(), re.M)
    complete_rounds = re.findall(r'^round (\d+):', Path(build['build_log']).read_text(), re.M)
    if (discovery['max_rounds'] != 1 or discovery['frames_per_round'] != 2 or
            discovery['observed_frames'] != 0 or not discovery['observed_halt'].startswith('missing code at 0x00110000 ') or
            limited_rounds != ['1'] or complete_rounds != ['1', '2'] or
            complete['max_rounds'] != 3 or complete['observed_frames'] != 2 or complete['observed_halt'] != 'frame limit reached'):
        raise RuntimeError('Actual discovery did not obey the one-round bound and convergence control')
    if any(name.startswith('vu1/') for name in discovery['discovery_files']):
        raise RuntimeError('One-round control unexpectedly recorded a VU program')
    limited_paths = [Path(limited['runner']), Path(limited['elf']), limited_origin_path,
                     limited_state / 'games' / args.game / 'build-gs.json',
                     Path(limited['build_log']).parent / 'build' / ('native-' + args.game) / 'libps2game.a']
    limited_frozen = {str(p): (sha(p), p.stat().st_mtime_ns) for p in limited_paths}
    dump = work / 'owned-mailbox.ram'
    output, _, _ = run('one-round-run', [*limited_cli, 'run', args.game, '--native-gs', '--headless',
        '--frames', '8', '--timeout', '30', '--scale', '1'], extra={'PS2_DUMP': str(dump)})
    text, stopped = runtime_log(output, limited_state)
    if int(stopped[0]) != 8 or '[aot] vu1_interpreted_calls=1' not in text:
        raise RuntimeError('One-round build did not expose its real VU fallback')
    boot = read_ram(dump, 'SMOK_000.00')
    with dump.open('rb') as source:
        source.seek(PIXEL_MAILBOX)
        pixels = list(struct.unpack('<4I', source.read(16)))
        source.seek(VU_MAILBOX)
        vu = struct.unpack('<I', source.read(4))[0]
    if pixels != [COLOR] * 4 or vu != VU_VALUE:
        raise RuntimeError('Discovery bound changed literal GS/VU results')
    dump.unlink()
    if limited_frozen != {str(p): (sha(p), p.stat().st_mtime_ns) for p in limited_paths}:
        raise RuntimeError('Run changed the limited-discovery artifact')
    round_report = {'ceiling_1_actual_rounds': 1, 'ceiling_3_actual_rounds': 2,
                    'limited_observed_frames': 0, 'limited_observed_halt': discovery['observed_halt'],
                    'complete_observed_frames': 2, 'complete_observed_halt': complete['observed_halt'],
                    'limited_final_VU_interpreted_calls': 1, 'complete_final_VU_interpreted_calls': 0,
                    'final_FIFO': pixels, 'final_VU': vu, 'final_boot': boot,
                    'limited_final_cycles': int(stopped[1]), 'both_cached_artifacts_preserved': True,
                    'whole_state_or_timing_equivalence_qualified': False}

    # Observe the actual native child while SDK run_logged owns its independent
    # group. Keep only matching own PID/PGID metadata, never global arguments.
    label = 'native-timeout'
    observer, done = {}, threading.Event()
    def observe():
        until = time.monotonic() + 15
        while not done.is_set() and time.monotonic() < until:
            marker = work / (label + '-process.json')
            try:
                parent = json.loads(marker.read_text())['pid']
                listing = subprocess.run(['ps', '-axo', 'pid=,ppid=,pgid=,comm='],
                    capture_output=True, text=True, check=True, timeout=3).stdout
                for line in listing.splitlines():
                    parts = line.strip().split(None, 3)
                    if len(parts) == 4 and int(parts[1]) == parent and Path(parts[3]).name == 'ps2run':
                        pid, pgid = int(parts[0]), int(parts[2])
                        os.kill(pid, 0)
                        observer.update(pid=pid, pgid=pgid, CLI_pid=parent, observed_alive=True)
                        return
            except (FileNotFoundError, json.JSONDecodeError):
                pass
            except BaseException as error:
                observer['error'] = repr(error)
                return
            done.wait(0.04)
    watch = threading.Thread(target=observe)
    watch.start()
    timeout_error = None
    try:
        _, errors, elapsed = run(label, [*command, 'run', args.game, '--native-gs', '--headless',
            '--frames', '1000000', '--timeout', '3', '--scale', '1'], expected=1, seconds=20)
    except BaseException as error:
        timeout_error = error
    finally:
        done.set()
        watch.join(timeout=5)
        cleanup = None
        if observer.get('observed_alive'):
            cleanup = finish_observed_native(observer)
            (work / 'native-timeout-cleanup.json').write_text(json.dumps(cleanup, indent=2) + '\n')
            if not cleanup['complete']:
                raise RuntimeError('Observed native process cleanup incomplete: ' + repr(cleanup)) from timeout_error
    if timeout_error:
        raise timeout_error
    if watch.is_alive() or not observer.get('observed_alive') or observer.get('error'):
        raise RuntimeError('Actual native timeout child was not observed: ' + repr(observer))
    if cleanup['needed']:
        raise RuntimeError('SDK timeout left the native process or group alive; failure cleanup completed')
    if 'Process stopped' not in errors or elapsed < 3 or observer['pid'] != observer['pgid']:
        raise RuntimeError('Native timeout did not exercise the actual SDK deadline/group contract')
    preserve()
    result = {'format': 1, 'passed': True, 'host_os': sys.platform, 'host_arch': platform.machine(),
              'CLI_SHA256': sha(cli), 'native_runner_SHA256': frozen['runner'][0],
              'scope': 'Own direct ISO EE/VU AOT+GS; actual public run options and SDK timeout. Not game/physical AV/FPS acceptance.',
              'project_environment_and_explicit_precedence': True, 'inspection_did_not_create_state': True,
              'actual_runs': runs, 'discovery_round_limit': round_report,
              'invalid_discovery_bounds_refused_without_state': [v[0] for v in bounds],
              'invalid_bounds_refused_before_launch': [v[0] for v in invalid],
              'timeout': {**observer, 'requested_seconds': 3, 'wall_seconds': elapsed,
                          'native_PID_and_PGID_absent_after_CLI_return': True, 'failure_cleanup': cleanup},
              'selected_cache_SHA256_mtime_preserved': 5, 'own_ISO_preserved': True,
              'physical_window_or_audio_opened': False, 'global_CLI_option_matrix_complete': False,
              'goal_complete': False}
    (work / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
