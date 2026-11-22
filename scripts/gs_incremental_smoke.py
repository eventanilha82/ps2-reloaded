#!/usr/bin/env python3
"""Public direct-ISO incremental lifecycle with an owned EE/VU/GS program."""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import signal
import shutil
import struct
import sys
import threading
import time

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
OWN_ISO = 'f027d07811bcae630216a6ff399302bf68db8c44090b31c7ca11ca1681e99f0f'


def sha(path):
    with Path(path).open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, default=ROOT)
    parser.add_argument('--cli', type=Path, required=True)
    parser.add_argument('--source-archive', type=Path, required=True)
    parser.add_argument('--spu2', choices=['pcsx2', 'web-recomp'], default='pcsx2')
    parser.add_argument('--work', type=Path, required=True, help='Fresh owned output directory')
    args = parser.parse_args()
    if sys.platform not in ('darwin', 'linux'):
        parser.error('This process-observation proof requires native macOS or Linux')
    project, cli, archive = args.project.resolve(), args.cli.resolve(), args.source_archive.resolve()
    sys.path[:0] = [str(project / 'scripts'), str(project / 'tests')]
    from ee_reference_smoke import bounded
    from gs_smoke import interrupted
    from cli_options_smoke import finish_observed_native
    from synthetic import make_iso
    from native_gs_iso_fixture import fixture, COLOR, PIXEL_MAILBOX, VU_MAILBOX, VU_VALUE
    from boot_identity_fixture import read_ram
    signal.signal(signal.SIGTERM, interrupted)
    if sha(archive) != json.loads((project / 'native/gs_wgpu/source.json').read_text())['archive_sha256']:
        raise ValueError('GS archive differs from the pinned source')
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    state = work / 'state'
    iso = make_iso(work / "Own d'Ação.ISO", elf=fixture())
    if sha(iso) != OWN_ISO:
        raise ValueError('This cancellation proof needs the exact owned ISO fixture')
    iso.chmod(0o444)
    frozen_iso = sha(iso), iso.stat().st_mtime_ns
    environment = {k: v for k, v in os.environ.items()
                   if not k.startswith(('PS2_', 'SDL_', 'DYLD_', 'LD_', 'VK_', 'MESA_'))
                   and k != 'PS2RECOMP_PROJECT'}
    environment.update(REA_NO_FETCH='1', PYTHONDONTWRITEBYTECODE='1',
                       SDL_AUDIODRIVER='dummy', PS2_GS='off', PS2_VU_JIT='0')
    if sys.platform == 'linux':
        icds = list(Path('/usr/share/vulkan/icd.d').glob('lvp_icd.*.json'))
        if len(icds) != 1:
            raise ValueError('A unique installed Lavapipe ICD is required')
        environment['VK_ICD_FILENAMES'] = str(icds[0])
    command = [str(cli), '--project', str(project), '--state-dir', str(state)]
    processes, observations, selections, protected = [], [], [], {}

    def call(label, argv, *, expected=0, extra=None, seconds=900):
        error = None
        try:
            output = bounded(argv, work, {**environment, **(extra or {})}, label, seconds, cwd=work)
        except RuntimeError as failure:
            error = failure
            output = (work / (label + '.stdout')).read_text()
        process = json.loads((work / (label + '-process.json')).read_text())
        if (process['exit'] != expected or process['reaped'] is not True or
                process['group_absent'] is not True or process['forced_kill'] is not False):
            raise RuntimeError('Unexpected CLI result/process ownership: ' + label) from error
        processes.append({'name': label, 'expected_exit': expected, **process})
        (work / 'processes.json').write_text(json.dumps(processes, indent=2) + '\n')
        if frozen_iso != (sha(iso), iso.stat().st_mtime_ns):
            raise RuntimeError('Own input ISO changed')
        print(json.dumps({'step': label, 'exit': process['exit']}), flush=True)
        return output, (work / (label + '.stderr')).read_text()

    def freeze(selected):
        build = selected['build']
        stage = Path(build['build_log']).parent
        artifact = Path(build['runner']).parent
        origin = json.loads((artifact / 'origin.json').read_text())
        aot = origin['aot_source'] if origin['format'] == 2 else origin['aot_source']['current']
        paths = [Path(build['runner']), Path(build['elf']), artifact / 'origin.json',
                 stage / 'build' / ('native-' + game) / 'libps2game.a']
        paths += [stage / 'runtime/include' / name for name in aot['aot_binding']['runtime_headers']]
        paths += [stage / 'generated' / game / name for name in aot['generated_files']]
        paths += [stage / 'games' / game / name for name in aot['discovery_files']]
        protected.update({str(p): (sha(p), p.stat().st_mtime_ns) for p in paths})
        (work / 'protected-inputs.json').write_text(json.dumps(protected, indent=2) + '\n')
        (work / ('receipt-' + str(len(selections)) + '.json')).write_bytes(receipt.read_bytes())
        selections.append({'origin_SHA256': selected['origin_sha256'], 'format': origin['format'],
                           'runner_SHA256': build['executable_sha256'], 'generated_units': build['generated_units']})
        return origin

    def preserve():
        if protected != {name: (sha(Path(name)), Path(name).stat().st_mtime_ns) for name in protected}:
            raise RuntimeError('An earlier native artifact/AOT/input changed')
        if marker_frozen != (sha(marker), marker.stat().st_mtime_ns):
            raise RuntimeError('Persistent save marker changed')
        if (receipt.parent / 'build.json').exists():
            raise RuntimeError('Native lifecycle created an ordinary receipt')

    def run_literal(label, fallback, *, record=None):
        dump = work / (label + '.ram')
        extra = {'PS2_DUMP': str(dump)}
        if record is not None:
            extra['PS2_VU_RECORD'] = str(record)
        output, _ = call(label, [*command, 'run', game, '--native-gs', '--headless',
            '--frames', '8', '--timeout', '30', '--scale', '1'], extra=extra, seconds=45)
        log = Path(output.split('Process exited. Log: ', 1)[1].strip())
        text = log.read_text()
        stopped = re.findall(r'^\[ee\] stopped after (\d+) frames, (\d+) cycles: (.+)$', text, re.M)
        if (len(stopped) != 1 or stopped[0][0] != '8' or stopped[0][2] != 'frame limit reached' or
                f'[aot] vu1_interpreted_calls={fallback}' not in text):
            raise RuntimeError('Wrong native stop or VU coverage')
        boot = read_ram(dump, 'SMOK_000.00')
        with dump.open('rb') as source:
            source.seek(PIXEL_MAILBOX)
            pixels = list(struct.unpack('<4I', source.read(16)))
            source.seek(VU_MAILBOX)
            vu = struct.unpack('<I', source.read(4))[0]
        if pixels != [COLOR] * 4 or vu != VU_VALUE:
            raise RuntimeError('Incremental build changed literal GS/VU results')
        row = {'name': label, 'frames': 8, 'cycles': int(stopped[0][1]), 'RAM_SHA256': sha(dump),
               'RAM_bytes': dump.stat().st_size, 'boot': boot, 'FIFO': pixels,
               'VU': vu, 'VU_interpreted_calls': fallback}
        encoded = dump.with_suffix('.ram.gz')
        with dump.open('rb') as source, gzip.open(encoded, 'wb', compresslevel=6) as target:
            shutil.copyfileobj(source, target)
        row['retained_RAM'] = {'path': str(encoded), 'SHA256': sha(encoded)}
        dump.unlink()  # Only this owned raw RAM; compressed bytes remain for diagnosis.
        if observations and any(row[key] != observations[0][key] for key in
                ('cycles', 'RAM_SHA256', 'RAM_bytes', 'boot', 'FIFO', 'VU')):
            raise RuntimeError('Own RAM/cycles/outputs differ across the incremental lifecycle')
        observations.append(row)
        preserve()
        return row

    inspected, _ = call('inspect-own', [*command, 'inspect', str(iso)], seconds=20)
    game = json.loads(inspected)['game_id']
    receipt = state / 'games' / game / 'build-gs.json'
    output, _ = call('initial-one-round-build', [*command, 'build-gs', 'auto', str(archive),
        '--iso', str(iso), '--frames', '2', '--rounds', '1', '--spu2', args.spu2])
    first = json.loads(output)
    marker = Path(first['build']['save_dir']) / 'player-save-marker'
    marker.parent.mkdir(parents=True, exist_ok=True)
    marker.write_bytes(b'owned persistent save marker\n')
    marker_frozen = sha(marker), marker.stat().st_mtime_ns
    initial = freeze(first)
    if initial['format'] != 2 or initial['aot_source']['observed_frames'] != 0:
        raise RuntimeError('The seed must have real limited discovery')
    recordings = work / 'recorded-VU'
    recordings.mkdir()
    run_literal('before-update-record-VU', 1, record=recordings)
    recorded = {p.name: (sha(p), p.stat().st_mtime_ns) for p in recordings.glob('*.bin')}
    if len(recorded) != 1 or any(p.stat().st_size != 16384 for p in recordings.glob('*.bin')):
        raise RuntimeError('Owned run did not record its actual VU program')
    flags = ['--native-gs', '--source-archive', str(archive)]
    negative = []

    def refused(label, argv, reason, *, before_stage=True):
        previous = receipt.read_bytes()
        stages = set((state / 'builds').iterdir())
        _, errors = call(label, argv, expected=1, seconds=45)
        if reason not in errors or receipt.read_bytes() != previous:
            raise RuntimeError('Wrong refusal or changed selected receipt: ' + label)
        if before_stage and stages != set((state / 'builds').iterdir()):
            raise RuntimeError('Invalid input prepared a new stage: ' + label)
        negative.append(label)

    empty = work / 'empty-VU'
    empty.mkdir()
    refused('empty-VU-refused', [*command, 'compile-vu', game, str(empty), *flags], 'No 16 KiB VU recordings')
    invalid = work / 'invalid-VU'
    invalid.mkdir()
    (invalid / '0123456789abcdef_4000.bin').write_bytes(bytes(16384))
    refused('invalid-PC-refused', [*command, 'compile-vu', game, str(invalid), *flags], 'Invalid VU recording')
    refused('ordinary-update-remains-explicit', [*command, 'refresh-runtime', game], 'No build')
    first_stage = Path(first['build']['build_log']).parent
    generated = first_stage / 'generated' / game / next(n for n in initial['aot_source']['generated_files'] if n.endswith('.cpp'))
    original_bytes, stat = generated.read_bytes(), generated.stat()
    try:
        generated.write_bytes(original_bytes + b'\n// owned negative control\n')
        refused('changed-generated-refused', [*command, 'refresh-runtime', game, *flags], 'Previous native generated inventory changed')
    finally:
        generated.write_bytes(original_bytes)
        os.utime(generated, ns=(stat.st_atime_ns, stat.st_mtime_ns))
    preserve()

    # Stop a real mid-build public update, observing the SDK's separate Bash
    # group. The normal CLI must reap it; failure cleanup keeps the test failed.
    done, observed = threading.Event(), {}
    stages = set((state / 'builds').iterdir())
    label = 'interrupted-native-update'
    def interrupt_update():
        import subprocess
        try:
            until = time.monotonic() + 180
            while not done.is_set() and time.monotonic() < until:
                for candidate in set((state / 'builds').iterdir()) - stages:
                    log = candidate / 'build.log'
                    if not log.is_file() or '== [6/6] builds' not in log.read_text(errors='replace'):
                        continue
                    root = json.loads((work / (label + '-process.json')).read_text())['pid']
                    listing = subprocess.run(['ps', '-axo', 'pid=,ppid=,pgid=,comm='],
                        capture_output=True, text=True, check=True, timeout=3).stdout
                    for line in listing.splitlines():
                        parts = line.strip().split(None, 3)
                        if len(parts) == 4 and int(parts[1]) == root and Path(parts[3]).name == 'bash':
                            observed.update(pid=int(parts[0]), pgid=int(parts[2]), CLI_pid=root,
                                            observed_alive=True, stage=str(candidate), phase='original port.sh final native build')
                            os.kill(root, signal.SIGINT)
                            observed['SIGINT_sent_to_owned_CLI'] = True
                            return
                done.wait(0.04)
        except BaseException as error:
            observed['error'] = repr(error)
    thread = threading.Thread(target=interrupt_update)
    thread.start()
    previous = receipt.read_bytes()
    try:
        _, errors = call(label, [*command, 'compile-vu', game, str(recordings), *flags], expected=1, seconds=210)
    finally:
        done.set()
        thread.join(timeout=5)
        if observed.get('observed_alive'):
            observed['cleanup'] = finish_observed_native(observed)
        (work / 'interrupted-update.json').write_text(json.dumps(observed, indent=2) + '\n')
    if (thread.is_alive() or observed.get('error') or not observed.get('SIGINT_sent_to_owned_CLI') or
            not observed.get('cleanup', {}).get('complete') or observed['cleanup']['needed'] or
            receipt.read_bytes() != previous or 'Process stopped' not in errors):
        raise RuntimeError('Actual native cancellation did not retain selection and close its process group: ' + repr(observed))
    preserve()

    output, _ = call('compile-VU-retry', [*command, 'compile-vu', game, str(recordings), *flags])
    updated = json.loads(output)
    second = freeze(updated)
    step = second['aot_source']
    if (second['format'] != 3 or step['operation'] != 'compile-vu' or
            step['parent_origin_sha256'] != first['origin_sha256'] or
            step['initial_discovery'] != initial['aot_source'] or
            step['recording_inputs'] != {n: v[0] for n, v in recorded.items()}):
        raise RuntimeError('VU update lost explicit initial/current/parent provenance')
    run_literal('after-compile-VU', 0)
    conflict = work / 'conflicting-VU'
    conflict.mkdir()
    name = next(iter(recorded))
    contents = bytearray((recordings / name).read_bytes())
    contents[0] ^= 1
    (conflict / name).write_bytes(contents)
    refused('conflicting-recording-refused', [*command, 'compile-vu', game, str(conflict), *flags], 'Conflicting VU recording')
    stage = Path(updated['build']['build_log']).parent
    aot = stage / 'build' / ('native-' + game) / 'libps2game.a'
    original_bytes, stat = aot.read_bytes(), aot.stat()
    try:
        damaged = bytearray(original_bytes)
        damaged[0] ^= 1
        aot.write_bytes(damaged)
        refused('changed-AOT-refused', [*command, 'refresh-runtime', game, *flags], 'AOT archive/runtime binding changed')
    finally:
        aot.write_bytes(original_bytes)
        os.utime(aot, ns=(stat.st_atime_ns, stat.st_mtime_ns))
    preserve()
    output, _ = call('refresh-runtime', [*command, 'refresh-runtime', game, *flags])
    refreshed = json.loads(output)
    third = freeze(refreshed)
    step = third['aot_source']
    if (third['format'] != 3 or step['operation'] != 'refresh-runtime' or
            step['parent_origin_sha256'] != updated['origin_sha256'] or
            step['initial_discovery'] != initial['aot_source'] or step['recording_inputs']):
        raise RuntimeError('Refresh lost direct lineage or invented a new discovery/input')
    run_literal('after-refresh-runtime', 0)
    call('final-public-verify', [*command, 'verify', game, '--native-gs'], seconds=30)
    preserve()
    if recorded != {p.name: (sha(p), p.stat().st_mtime_ns) for p in recordings.glob('*.bin')}:
        raise RuntimeError('Original recorded VU input changed')
    result = {'format': 1, 'passed': True, 'host_os': sys.platform, 'host_arch': platform.machine(),
              'backend': refreshed['backend'], 'SPU2': args.spu2, 'CLI_SHA256': sha(cli),
              'own_ISO_SHA256': OWN_ISO, 'game_id': game, 'state': str(state),
              'scope': 'Owned public direct-ISO build, VU recording, incremental update/cancellation/retry and runtime refresh; no retail game, physical AV or FPS acceptance.',
              'observations': observations, 'native_selections': selections, 'refused_controls': negative,
              'actual_mid_build_cancellation': observed, 'protected_prior_artifact_AOT_header_generated_discovery_files': len(protected),
              'source_ISO_and_VU_recordings_SHA256_mtime_preserved': True, 'persistent_save_marker_preserved': True,
              'ordinary_receipt_created': False, 'whole_owned_RAM_and_cycles_equal': True,
              'physical_window_or_audio_opened': False, 'global_CLI_option_matrix_complete': False,
              'goal_complete': False}
    (work / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
