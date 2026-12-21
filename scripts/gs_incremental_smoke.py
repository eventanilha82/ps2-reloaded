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
RAM_BYTES = (32 + 2 + 2) * 1024 * 1024  # EE, IOP and SPU2


def sha(path):
    with Path(path).open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def json_result(output):
    output = output.lstrip()
    return json.loads(output if output.startswith('{') else output[output.index('\n{') + 1:])


def cancel_posix_update(work, stage_root, call, argv):
    import subprocess
    from cli_options_smoke import finish_observed_native

    done, observed = threading.Event(), {}
    stages = set(stage_root.iterdir())
    label = 'interrupted-native-update'

    def interrupt_update():
        try:
            until = time.monotonic() + 180
            while not done.is_set() and time.monotonic() < until:
                for candidate in set(stage_root.iterdir()) - stages:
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
    try:
        _, errors = call(label, argv, expected=1, seconds=210)
    finally:
        done.set()
        thread.join(timeout=5)
        if observed.get('observed_alive'):
            observed['cleanup'] = finish_observed_native(observed)
        (work / 'interrupted-update.json').write_text(json.dumps(observed, indent=2) + '\n')
    if (thread.is_alive() or observed.get('error') or not observed.get('SIGINT_sent_to_owned_CLI') or
            not observed.get('cleanup', {}).get('complete') or observed['cleanup']['needed'] or
            'Process stopped' not in errors):
        raise RuntimeError('Actual native cancellation did not close its process group: ' + repr(observed))
    return observed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, default=ROOT)
    parser.add_argument('--cli', type=Path, required=True)
    parser.add_argument('--source-archive', type=Path, required=True)
    parser.add_argument('--dependency-archives', type=Path, help='Packaged Windows GS/SDL archives')
    parser.add_argument('--supervisor', type=Path, help='Native Windows build-Job adapter')
    parser.add_argument('--spu2', choices=['pcsx2', 'web-recomp', 'default'], default='pcsx2',
                        help="'default' omits the option from the launcher's build-gs invocation")
    parser.add_argument('--package-default', action='store_true',
                        help='Exercise ordinary commands with the native profile of an extracted candidate')
    parser.add_argument('--work', type=Path, required=True, help='Fresh owned output directory')
    args = parser.parse_args()
    spu2_option = None if args.spu2 == 'default' else args.spu2
    expected_spu2 = spu2_option or 'web-recomp'
    windows = sys.platform == 'win32'
    targets = {'darwin': 'metal', 'linux': 'vulkan', 'win32': 'direct3d12'}
    if sys.platform not in targets:
        parser.error('This proof requires a supported native GS host')
    if windows and not (args.dependency_archives and args.supervisor):
        parser.error('Native Windows requires --dependency-archives and --supervisor')
    if not windows and (args.dependency_archives or args.supervisor):
        parser.error('--dependency-archives and --supervisor apply to native Windows')
    backend = targets[sys.platform]
    project, cli, archive = args.project.resolve(), args.cli.resolve(), args.source_archive.resolve()
    sys.path[:0] = [str(project / 'scripts'), str(project / 'tests')]
    if args.package_default:
        from package_framework import verify
        gs = verify(project, installed=True).get('native_gs', {})
        expected_cli = project / ('bin/ps2-reloaded.exe' if windows else 'bin/ps2-reloaded')
        if (project != ROOT or cli != expected_cli or not gs.get('default_backend_changed') or
                gs.get('backend') != backend or spu2_option is not None or
                archive != project / gs['source_archive']):
            parser.error('--package-default requires the extracted native-default package and --spu2 default')
    from ee_reference_smoke import bounded
    from gs_smoke import interrupted
    from synthetic import make_iso
    from native_gs_iso_fixture import fixture, COLOR, PIXEL_MAILBOX, VU_MAILBOX, VU_VALUE
    from boot_identity_fixture import read_ram
    from native_test_process import windows_job
    signal.signal(signal.SIGTERM, interrupted)
    archive_stamp = sha(archive), archive.stat().st_mtime_ns
    if archive_stamp[0] != json.loads((project / 'native/gs_wgpu/source.json').read_text())['archive_sha256']:
        raise ValueError('GS archive differs from the pinned source')
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    state = work / 'state'
    stage_root = project / '.work/win-aot' if windows else state / 'builds'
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
    if windows:
        environment['PS2_GS_ADAPTER'] = 'warp'
    if sys.platform == 'linux':
        icds = list(Path('/usr/share/vulkan/icd.d').glob('lvp_icd.*.json'))
        if len(icds) != 1:
            raise ValueError('A unique installed Lavapipe ICD is required')
        environment['VK_ICD_FILENAMES'] = str(icds[0])
    command = [str(cli), '--project', str(project), '--state-dir', str(state)]
    select_profile = [] if args.package_default else ['--native-gs']
    processes, observations, selections, protected = [], [], [], {}

    def call(label, argv, *, expected=0, extra=None, seconds=900, cancel_stage=None):
        env = {**environment, **(extra or {})}
        if windows:
            process, output = windows_job(args.supervisor.resolve(), label, argv, work, work, env,
                                          seconds, cancel_stage=cancel_stage)
            errors = output
            if cancel_stage is not None:
                if process.get('cancelled_after_prepare') is not True or 'exit' in process:
                    raise RuntimeError('Windows Job did not observe the interrupted update')
            elif process.get('exit') != expected:
                raise RuntimeError(f'Unexpected CLI result: {label}: {output[-2000:]}')
        else:
            output = bounded(argv, work, env, label, seconds, cwd=work, expected_exit=expected)
            errors = (work / (label + '.stderr')).read_text(encoding='utf-8')
            process = json.loads((work / (label + '-process.json')).read_text(encoding='utf-8'))
            if (process['expected_exit'] != expected or process['exit'] != expected or process['reaped'] is not True or
                    process['group_absent'] is not True or process['forced_kill'] is not False):
                raise RuntimeError('Unexpected CLI result/process ownership: ' + label)
        processes.append({'name': label, 'expected_exit': expected, **process})
        (work / 'processes.json').write_text(json.dumps(processes, indent=2) + '\n')
        if frozen_iso != (sha(iso), iso.stat().st_mtime_ns):
            raise RuntimeError('Own input ISO changed')
        print(json.dumps({'step': label, 'exit': process.get('exit'), 'cancelled': cancel_stage is not None}), flush=True)
        return output, errors

    def aot_archive(stage):
        return stage / 'b/ps2game.lib' if windows else stage / 'build' / ('native-' + game) / 'libps2game.a'

    selected_stages = set()

    def freeze(selected):
        build = selected['build']
        stage = Path(build['build_log']).resolve().parent
        artifact = Path(build['runner']).parent
        origin_path = artifact / 'origin.json'
        if (stage.parent != stage_root.resolve() or stage in selected_stages or
                selected != json.loads(receipt.read_text(encoding='utf-8')) or
                selected['backend'] != backend or selected['spu2'] != expected_spu2 or
                sha(origin_path) != selected['origin_sha256'] or sha(build['runner']) != build['executable_sha256']):
            raise RuntimeError('Public CLI did not register the expected native artifact')
        selected_stages.add(stage)
        origin = json.loads(origin_path.read_text(encoding='utf-8'))
        aot = origin['aot_source'] if origin['format'] == 2 else origin['aot_source']['current']
        paths = [Path(build['runner']), Path(build['elf']), origin_path, aot_archive(stage)]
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
        if persistent != {path: (sha(path), path.stat().st_mtime_ns) for path in persistent}:
            raise RuntimeError('Persistent card or save marker changed')
        if (receipt.parent / 'build.json').exists():
            raise RuntimeError('Native lifecycle created an ordinary receipt')

    def run_literal(label, fallback, *, record=None):
        dump = work / (label + '.ram')
        extra = {'PS2_DUMP': str(dump)}
        if record is not None:
            extra['PS2_VU_RECORD'] = str(record)
        output, _ = call(label, [*command, 'run', game, *select_profile, '--headless',
            '--frames', '8', '--timeout', '30', '--scale', '1'], extra=extra, seconds=45)
        [log_name] = re.findall(r'^Process exited\. Log: (.+)$', output, re.M)
        log = Path(log_name)
        if not log.resolve().is_relative_to(state / 'logs'):
            raise RuntimeError('Native run log belongs to a different profile')
        text = log.read_text(encoding='utf-8')
        stopped = re.findall(r'^\[ee\] stopped after (\d+) frames, (\d+) cycles: (.+)$', text, re.M)
        mounted = re.findall(r'^\[mc\] card in slot 1: (.+)$', text, re.M)
        interpreted = [int(count) for count in re.findall(r'^\[aot\] vu1_interpreted_calls=(\d+)$', text, re.M)]
        required = (f'internal scale: requested=1 effective=1 backend=GS/{backend}',
                    f'[spu2] backend={expected_spu2}', '[host-lifecycle] GS and surface destroyed on owner',
                    f'EXPLICIT_STOP: AOT GS/{backend} returned result=0')
        if (len(stopped) != 1 or stopped[0][0] != '8' or stopped[0][2] != 'frame limit reached' or
                int(stopped[0][1]) <= 0 or interpreted != [fallback] or dump.stat().st_size != RAM_BYTES or
                len(mounted) != 1 or Path(mounted[0]).resolve() != card.resolve() or
                any(marker not in text for marker in required)):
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
               'VU': vu, 'VU_interpreted_calls': interpreted[0]}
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
    game = json_result(inspected)['game_id']
    receipt = state / 'games' / game / 'build-gs.json'
    dependency_flags = ['--dependency-archives', str(args.dependency_archives.resolve())] if windows else []
    spu2_flags = ['--spu2', spu2_option] if spu2_option is not None else []
    initial_build = ['build', str(iso)] if args.package_default else [
        'build-gs', 'auto', str(archive), '--iso', str(iso), *spu2_flags, *dependency_flags]
    output, _ = call('initial-one-round-build', [*command, *initial_build, '--frames', '2', '--rounds', '1'])
    first = json_result(output)
    saves = Path(first['build']['save_dir']).resolve()
    if saves != state / 'saves' / game / first['build']['elf_sha256']:
        raise RuntimeError('Unexpected save directory in the selected native profile')
    marker = saves / 'player-save-marker'
    card = saves / 'card.ps2'
    marker.parent.mkdir(parents=True, exist_ok=True)
    with marker.open('xb') as stream:
        stream.write(b'owned persistent save marker\n')
    with card.open('xb') as stream:
        stream.write(b'\xff' * (528 * 16384))
    persistent = {path: (sha(path), path.stat().st_mtime_ns) for path in (marker, card)}
    initial = freeze(first)
    if initial['format'] != 2 or initial['aot_source']['observed_frames'] != 0:
        raise RuntimeError('The seed must have real limited discovery')
    recordings = work / 'recorded-VU'
    recordings.mkdir()
    run_literal('before-update-record-VU', 1, record=recordings)
    recorded = {p.name: (sha(p), p.stat().st_mtime_ns) for p in recordings.glob('*.bin')}
    if len(recorded) != 1 or any(p.stat().st_size != 16384 for p in recordings.glob('*.bin')):
        raise RuntimeError('Owned run did not record its actual VU program')
    core_flags = ['--native-gs', '--source-archive', str(archive)]
    flags = [] if args.package_default else [*core_flags, *dependency_flags]
    negative = []

    def refused(label, argv, reason, *, before_stage=True):
        previous = receipt.read_bytes()
        stages = set(stage_root.iterdir())
        _, errors = call(label, argv, expected=1, seconds=45)
        if reason not in errors or receipt.read_bytes() != previous:
            raise RuntimeError('Wrong refusal or changed selected receipt: ' + label)
        if before_stage and stages != set(stage_root.iterdir()):
            raise RuntimeError('Invalid input prepared a new stage: ' + label)
        negative.append(label)

    empty = work / 'empty-VU'
    empty.mkdir()
    refused('empty-VU-refused', [*command, 'compile-vu', game, str(empty), *flags], 'No 16 KiB VU recordings')
    invalid = work / 'invalid-VU'
    invalid.mkdir()
    (invalid / '0123456789abcdef_4000.bin').write_bytes(bytes(16384))
    refused('invalid-PC-refused', [*command, 'compile-vu', game, str(invalid), *flags], 'Invalid VU recording')
    if args.package_default:
        refused('legacy-update-requires-legacy-build', [*command, 'refresh-runtime', game, '--legacy-gs'], 'No build')
    else:
        refused('ordinary-update-remains-explicit', [*command, 'refresh-runtime', game], 'No build')
    if windows:
        refused('windows-update-dependencies-required', [*command, 'compile-vu', game, str(recordings), *core_flags],
                'require --dependency-archives')
        refused('windows-refresh-dependencies-required', [*command, 'refresh-runtime', game, *core_flags],
                'require --dependency-archives')
    else:
        refused('windows-only-archives-refused', [*command, 'refresh-runtime', game, *core_flags,
                '--dependency-archives', str(work)], '--dependency-archives applies only to native Windows')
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

    update = [*command, 'compile-vu', game, str(recordings), *flags]
    previous = receipt.read_bytes()
    if windows:
        stages = {path.resolve() for path in stage_root.iterdir()}
        call('interrupted-native-update', update, expected=None, seconds=210, cancel_stage=stage_root)
        observed = processes[-1]
        stage = Path(observed['stage']).resolve()
        if stage.parent != stage_root.resolve() or stage in stages or not (stage / 'native-host.cmake').is_file():
            raise RuntimeError('The Windows Job did not cancel a new native update stage')
        (work / 'interrupted-update.json').write_text(json.dumps(observed, indent=2) + '\n')
    else:
        observed = cancel_posix_update(work, stage_root, call, update)
    if receipt.read_bytes() != previous:
        raise RuntimeError('Actual native cancellation changed the selected receipt')
    preserve()

    output, _ = call('compile-VU-retry', update)
    preserve()
    updated = json_result(output)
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
    aot = aot_archive(stage)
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
    preserve()
    refreshed = json_result(output)
    third = freeze(refreshed)
    step = third['aot_source']
    if (third['format'] != 3 or step['operation'] != 'refresh-runtime' or
            step['parent_origin_sha256'] != updated['origin_sha256'] or
            step['initial_discovery'] != initial['aot_source'] or step['recording_inputs']):
        raise RuntimeError('Refresh lost direct lineage or invented a new discovery/input')
    run_literal('after-refresh-runtime', 0)
    call('final-public-verify', [*command, 'verify', game, *select_profile], seconds=30)
    preserve()
    if recorded != {p.name: (sha(p), p.stat().st_mtime_ns) for p in recordings.glob('*.bin')}:
        raise RuntimeError('Original recorded VU input changed')
    if archive_stamp != (sha(archive), archive.stat().st_mtime_ns):
        raise RuntimeError('Packaged GS source archive changed')
    result = {'format': 1, 'passed': True, 'host_os': sys.platform, 'host_arch': platform.machine(),
              'backend': refreshed['backend'], 'SPU2': expected_spu2, 'initial_build_spu2_option': spu2_option,
              'package_native_default': args.package_default,
              'CLI_SHA256': sha(cli),
              'script_SHA256': sha(Path(__file__)), 'source_archive_SHA256': archive_stamp[0],
              'own_ISO_SHA256': OWN_ISO, 'game_id': game, 'state': str(state),
              'scope': 'Owned public direct-ISO build, VU recording, incremental update/cancellation/retry and runtime refresh; no retail game, physical AV or FPS acceptance.',
              'observations': observations, 'native_selections': selections, 'refused_controls': negative,
              'actual_mid_build_cancellation': observed, 'protected_prior_artifact_AOT_header_generated_discovery_files': len(protected),
              'source_ISO_and_VU_recordings_SHA256_mtime_preserved': True, 'persistent_save_marker_preserved': True,
              'mounted_card_SHA256_mtime_preserved': True, 'processes_reaped': len(processes),
              'ordinary_receipt_created': False, 'whole_owned_RAM_and_cycles_equal': True,
              'physical_window_or_audio_opened': False, 'global_CLI_option_matrix_complete': False,
              'goal_complete': False}
    (work / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
