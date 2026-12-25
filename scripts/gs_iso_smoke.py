#!/usr/bin/env python3
"""Own ISO through Rust/native discovery, registration, execution and state."""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import signal
import stat
import struct
import sys
import time
import tomllib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
from synthetic import make_iso
from native_gs_iso_fixture import fixture, BOOT_CONFIG, COLOR, PIXEL_MAILBOX, DISCOVERED_ENTRY, DISCOVERY_MAILBOX, DISCOVERY_VALUE, VU_MAILBOX, VU_VALUE
from boot_identity_fixture import read_ram
from ee_reference_smoke import bounded as run_bounded
from gs_state_smoke import check as check_native_states
from virtual_display import x11
from gs_smoke import interrupted
from state_request_smoke import build_checks as build_state_checks, check_matrix as check_state_matrix, execute as execute_state_test



def log_tail(path, label):
    if path.is_file():
        with path.open('rb') as source:
            source.seek(max(0, path.stat().st_size - 8192))
            print(f'[{label}]\n' + source.read(8192).decode(errors='replace'), file=sys.stderr)


def bounded(command, directory, env, name, timeout, **kwargs):
    try:
        return run_bounded(command, directory, env, name, timeout, **kwargs)
    except BaseException:
        for stream in ('stdout', 'stderr'):
            log_tail(directory / (name + '.' + stream), name + ' ' + stream)
        if name == 'native-ISO-build':
            for log in sorted((directory / 'state/builds').glob('native-*/build.log')):
                log_tail(log, 'native ISO build log')
        raise


def native_run_log(command, state, game_id, directory, env, name):
    logs = state / 'logs'
    before = set(logs.glob(f'{game_id}-*.log'))
    try:
        bounded(command, directory, env, name, 45)
    except BaseException:
        for log in sorted(set(logs.glob(f'{game_id}-*.log')) - before):
            log_tail(log, name + ' native host log')
        raise
    created = set(logs.glob(f'{game_id}-*.log')) - before
    if len(created) != 1:
        raise RuntimeError(f'{name} did not create exactly one log for {game_id}')
    return created.pop()


def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as source:
        for block in iter(lambda: source.read(1048576), b''):
            h.update(block)
    return h.hexdigest()


def check_consumer_cli_options(project, invocation, env, executable, archive, game_id):
    state = invocation / 'state'
    build = json.loads((state / 'games' / game_id / 'build-gs.json').read_text())['build']
    work = invocation / 'cli-options'
    script = project / 'scripts/cli_options_smoke.py'
    bounded([sys.executable, str(script), '--project', str(project), '--cli', str(executable),
             '--state', str(state), '--game', game_id, '--source-archive', str(archive),
             '--work', str(work)], invocation, env, 'consumer-cli-options', 1000, cwd=invocation)
    result = work / 'result.json'
    report = json.loads(result.read_text())
    if (report.get('passed') is not True or report.get('host_os') != sys.platform or
            report.get('host_arch') != platform.machine() or report.get('CLI_SHA256') != sha(executable) or
            report.get('native_runner_SHA256') != build['executable_sha256'] or
            report.get('own_ISO_SHA256') != build['iso_sha256'] or
            report.get('timeout', {}).get('native_PID_and_PGID_absent_after_CLI_return') is not True):
        raise RuntimeError('Extracted CLI option proof differs from the selected package, profile or host')
    return {'passed': True, 'host_os': report['host_os'], 'host_arch': report['host_arch'],
            'CLI_SHA256': report['CLI_SHA256'], 'script_SHA256': sha(script), 'result_SHA256': sha(result)}


def sync_project(project, work):
    """One reusable study project; verify its old source copies before updates."""
    inventory = work / 'project-inputs.json'
    if inventory.exists():
        for name, expected in json.loads(inventory.read_text()).items():
            if sha(project / name) != expected:
                raise RuntimeError('Study source changed outside the producer: ' + name)
    for name in ('native', 'crates', 'patches', 'scripts', 'licenses'):
        shutil.copytree(ROOT / name, project / name, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns('__pycache__', '*.pyc'))
    (project / 'tests').mkdir(exist_ok=True)
    shutil.copy2(ROOT / 'tests/spu2_routing_inputs.hpp', project / 'tests/spu2_routing_inputs.hpp')
    shutil.copy2(ROOT / 'tests/state_requests.cpp', project / 'tests/state_requests.cpp')
    shutil.copy2(ROOT / 'tests/memory_card.cpp', project / 'tests/memory_card.cpp')
    for name in ('Cargo.toml', 'Cargo.lock', 'third_party/pins.toml'):
        (project / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / name, project / name)
    files = {}
    for directory in ('native', 'crates', 'patches', 'scripts', 'licenses', 'tests'):
        for p in sorted((project / directory).rglob('*')):
            if p.is_file() and '__pycache__' not in p.parts and p.suffix != '.pyc':
                files[str(p.relative_to(project))] = sha(p)
    for name in ('Cargo.toml', 'Cargo.lock', 'third_party/pins.toml'):
        files[name] = sha(project / name)
    inventory.write_text(json.dumps(files, indent=2) + '\n')
    links = [(ROOT / 'third_party/ps2-web-recomp', project / 'third_party/ps2-web-recomp'),
             (ROOT / '.work/native-tools', project / '.work/native-tools')]
    if sys.platform == 'linux':
        (project / '.tools').mkdir(exist_ok=True)
        links += [(ROOT / '.tools' / name, project / '.tools' / name)
                  for name in ('native', 'python') if (ROOT / '.tools' / name).exists()]
    else:
        links.append((ROOT / '.tools', project / '.tools'))
    for source, target in links:
        if target.is_symlink():
            if target.resolve() != source.resolve():
                raise RuntimeError('Unexpected study dependency link')
        elif target.exists():
            raise RuntimeError('Unexpected study dependency directory')
        else:
            target.symlink_to(source, target_is_directory=True)
    if sys.platform == 'linux':
        name = tomllib.loads((ROOT / 'third_party/pins.toml').read_text())['gs_vulkan']['shaderc']['source_dir']
        if not (project / name).exists():
            shutil.copytree(ROOT / name, project / name)


def compress_owned(path):
    encoded = path.with_suffix(path.suffix + '.gz')
    digest = sha(path)
    with path.open('rb') as source, gzip.open(encoded, 'wb', compresslevel=6) as target:
        shutil.copyfileobj(source, target)
    with gzip.open(encoded, 'rb') as source:
        actual = hashlib.file_digest(source, 'sha256').hexdigest()
    if actual != digest:
        raise RuntimeError('Own output compression changed bytes')
    path.unlink()  # Only this test's freshly generated output, never player data.
    return {'file': str(encoded), 'raw_SHA256': digest, 'encoded_SHA256': sha(encoded), 'bytes': encoded.stat().st_size}


def main():
    signal.signal(signal.SIGTERM, interrupted)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-archive', type=Path, required=True)
    parser.add_argument('--cli', type=Path, default=ROOT / 'target/debug/ps2-reloaded')
    parser.add_argument('--work', type=Path, help='Reuse this own source/component study, keeping each execution separate')
    parser.add_argument('--spu2', choices=('web-recomp', 'pcsx2'), default='pcsx2')
    parser.add_argument('--consumer-project', type=Path, help='Exercise this extracted package without checkout links or copied tools')
    parser.add_argument('--cli-options', action='store_true', help='Check public CLI options using the extracted test and its own ISO state')
    parser.add_argument('--component-checks', action='store_true')
    parser.add_argument('--virtual-window', action='store_true')
    args = parser.parse_args()
    if sys.platform not in ('darwin', 'linux') or platform.machine() not in ('arm64', 'aarch64', 'x86_64'):
        parser.error('Requires a supported native execution environment')
    if args.cli_options and not args.consumer_project:
        parser.error('--cli-options requires --consumer-project')
    work = (args.work or ROOT / '.work/gs-iso-smoke' / str(time.time_ns())).resolve()
    work.mkdir(parents=True, exist_ok=True)
    if args.consumer_project:
        project = args.consumer_project.resolve()
        # Run the installed test and CLI, including every helper/source import.
        if project != ROOT or not work.is_relative_to(project / '.work'):
            raise RuntimeError('Consumer proof must run its packaged script with an owned in-package work directory')
        from package_framework import verify
        verify(project, installed=True)
        if args.cli.resolve() != project / 'bin/ps2-reloaded':
            raise RuntimeError('Consumer proof must use its extracted native launcher')
        shaderc = tomllib.loads((project / 'third_party/pins.toml').read_text())['gs_vulkan']['shaderc']['source_dir'] if sys.platform == 'linux' else '.tools'
        for name in ('third_party/ps2-web-recomp', '.work/native-tools', '.tools/native', shaderc):
            path = project / name
            if path.is_symlink() or not path.is_dir() or not path.resolve().is_relative_to(project):
                raise RuntimeError('Consumer dependency is missing or linked outside its package: ' + name)
    else:
        project = work / "Project d'Ação"
        for name in ('games', 'third_party', '.work'):
            (project / name).mkdir(parents=True, exist_ok=True)
        sync_project(project, work)
    invocation = work / ('run-' + str(time.time_ns()))
    for name in ('home', 'tmp', 'cache', 'xdg'):
        (invocation / name).mkdir(parents=True, exist_ok=True)
    (invocation / 'xdg').chmod(0o700)
    if not args.consumer_project and list((project / 'games').glob('*.toml')):
        raise RuntimeError('Generic ISO proof requires a study with no title manifests; use a fresh --work')
    iso = make_iso(invocation / 'Own.ISO', elf=fixture(), cnf=BOOT_CONFIG)
    iso_hash = sha(iso)
    iso.chmod(0o444)
    env = {k: v for k, v in os.environ.items() if not k.startswith(('PS2_', 'SDL_', 'DYLD_', 'LD_', 'VK_', 'MESA_'))}
    env.update(HOME=str(invocation / 'home'), TMPDIR=str(invocation / 'tmp'),
               XDG_CACHE_HOME=str(invocation / 'cache'), XDG_RUNTIME_DIR=str(invocation / 'xdg'),
               REA_NO_FETCH='1', PS2_GS='off', PS2_VU_JIT='0', SDL_AUDIODRIVER='dummy')
    if sys.platform == 'linux':
        icds = sorted(Path('/usr/share/vulkan/icd.d').glob('lvp_icd.*.json'))
        if len(icds) != 1:
            raise RuntimeError('An explicit unique software Vulkan ICD is required by this smoke')
        env['VK_ICD_FILENAMES'] = str(icds[0])
    cli = [str(args.cli.resolve()), '--project', str(project), '--state-dir', str(invocation / 'state')]
    state = invocation / 'state'
    doctor_state = invocation / 'doctor-state-must-remain-absent'
    def doctor(label):
        output = bounded([cli[0], '--project', str(project), '--state-dir', str(doctor_state), 'doctor'],
                         invocation, env, label, 60)
        values = re.findall(r'^Native generators: (.+)$', output, re.M)
        directories = re.findall(r'^Generator directory: (.+)$', output, re.M)
        target = 'vulkan' if sys.platform == 'linux' else 'metal'
        if (len(values) != 1 or len(directories) != 1 or doctor_state.exists() or
            'Native GS target: ' + target not in output):
            raise RuntimeError('Actual native doctor state/backend/read-only contract failed')
        return values[0], Path(directories[0])
    before_doctor, before_directory = doctor('doctor-before-build')
    bootstrap_frozen = {}
    expected_adapted = None
    if args.consumer_project:
        expected_adapted = before_directory
        if sys.platform == 'darwin' and before_doctor == 'bootstrap':
            # The Mac bootstrap builds the original pair. Direct ISO build
            # must prepare its own adapted compilers while retaining that pair.
            if before_directory != project / '.work/native-tools' or before_directory.resolve() != before_directory:
                raise RuntimeError('Mac bootstrap compiler directory is outside its package path')
            expected_adapted = before_directory / 'adapted'
            for name in ('eerecomp', 'vurecomp'):
                compiler = before_directory / name
                if compiler.is_symlink() or not compiler.is_file() or compiler.stat().st_nlink != 1:
                    raise RuntimeError('Mac bootstrap compiler is not an independent package file: ' + name)
                bootstrap_frozen[compiler] = (sha(compiler), compiler.stat().st_mtime_ns)
        elif before_doctor != 'pending':
            raise RuntimeError('Fresh extracted consumer borrowed an existing native compiler')
        if expected_adapted.exists() or expected_adapted.is_symlink():
            raise RuntimeError('Fresh extracted consumer already has an adapted compiler directory')
    if before_doctor not in ('pending', 'bootstrap', 'unrecorded', 'adapted-verified', 'adapted-outdated'):
        raise RuntimeError('Unexpected pre-build tool availability')
    inspected = json.loads(bounded([*cli, 'inspect', str(iso)], invocation, env, 'inspect-generic', 30))
    game_id = inspected['game_id']
    if not game_id.startswith('ps2-smok-000-00-') or inspected['revision_status'] != 'fingerprinted-unverified':
        raise RuntimeError('Unregistered disc did not receive its generic experimental identity')
    for manifest in (project / 'games').glob('*.toml'):
        profile = tomllib.loads(manifest.read_text())
        if profile['game']['id'] == game_id or 'SMOK_000.00' in profile['source'].get('boot_ids', []):
            raise RuntimeError('Own ISO unexpectedly matches an installed title profile')
    normal = state / 'games' / game_id / 'build.json'
    if normal.exists():
        raise RuntimeError('The direct-ISO proof must not have an ordinary receipt')
    selected = json.loads(bounded([*cli, 'build-gs', 'auto', str(args.source_archive.resolve()),
        '--iso', str(iso), '--frames', '2', '--rounds', '3', '--spu2', args.spu2],
        invocation, env, 'native-ISO-build', 1200))
    if normal.exists():
        raise RuntimeError('Direct ISO build wrote an ordinary receipt')
    receipt = state / 'games' / game_id / 'build-gs.json'
    receipt_bytes = receipt.read_bytes()
    artifact = Path(selected['build']['runner']).parent
    origin = json.loads((artifact / 'origin.json').read_text())
    source = origin['aot_source']
    after_doctor, tool_directory = doctor('doctor-after-build')
    if after_doctor != 'adapted-verified':
        raise RuntimeError('Real generated native tools were not verified by doctor')
    if expected_adapted is not None and tool_directory != expected_adapted:
        raise RuntimeError('Direct ISO build did not create its adapted compilers at the expected path')
    doctor_files = [tool_directory / name for name in ('eerecomp', 'vurecomp', 'origin.json')]
    doctor_frozen = {str(path): (sha(path), path.stat().st_mtime_ns) for path in doctor_files}
    repeated_state, repeated_directory = doctor('doctor-cached')
    if (repeated_state != after_doctor or repeated_directory != tool_directory or
        doctor_frozen != {str(path): (sha(path), path.stat().st_mtime_ns) for path in doctor_files}):
        raise RuntimeError('Cached doctor changed compiler/receipt bytes or modification times')
    doctor_report = {'actual_public_command': True, 'before_build_state': before_doctor,
                     'after_build_state': after_doctor, 'cache_files_preserved': 3,
                     'bootstrap_compilers_preserved': len(bootstrap_frozen),
                     'requested_state_never_created': True, 'CLI_SHA256': sha(args.cli.resolve()),
                     'inspection_does_not_certify_build_readiness': True}
    if origin['format'] != 2 or source['kind'] != 'direct-iso' or 'normal_receipt_sha256' in origin:
        raise RuntimeError('Native ISO provenance is not explicit')
    build_stage = Path(selected['build']['build_log']).parent
    game = build_stage / 'games' / game_id
    entries = {int(value, 16) for value in (game / 'entries.txt').read_text().split()}
    if DISCOVERED_ENTRY not in entries:
        raise RuntimeError('The real indirect-entry discovery was not exercised')
    recordings = sorted((game / 'vu1').glob('*.bin'))
    if len(recordings) != 1 or not any(name.startswith('vu') and name.endswith('.cpp') for name in source['generated_files']):
        raise RuntimeError('Real VU recording/code generation was not exercised')
    if sha(recordings[0]) != source['discovery_files']['vu1/' + recordings[0].name]:
        raise RuntimeError('VU recording provenance differs')
    native_archive = build_stage / 'build' / ('native-' + game_id) / 'libps2game.a'
    cached = {'runner': Path(selected['build']['runner']), 'ELF': Path(selected['build']['elf']),
              'origin': artifact / 'origin.json', 'receipt': receipt, 'AOT_archive': native_archive}
    if len({path.resolve() for path in cached.values()}) != 5:
        raise RuntimeError('Cached native inputs are not five distinct files')
    frozen = {name: {'path': str(path), 'SHA256': sha(path), 'mtime_ns': path.stat().st_mtime_ns}
              for name, path in cached.items()}
    def assert_cached_inputs():
        if frozen != {name: {'path': str(path), 'SHA256': sha(path), 'mtime_ns': path.stat().st_mtime_ns}
                      for name, path in cached.items()}:
            raise RuntimeError('Run, control build or refusal changed cached AOT inputs')
    bounded([*cli, 'verify', game_id, '--native-gs'], invocation, env, 'verify', 30)
    final_runs = []
    ram = invocation / 'own.ram'
    for scale in (1, 2):
        run_env = dict(env, PS2_DUMP=str(ram)) if scale == 1 else env
        run_log = native_run_log(
            [*cli, 'run', game_id, '--native-gs', '--headless', '--frames', '8', '--timeout', '30', '--scale', str(scale)],
            state, game_id, invocation, run_env, f'run-{scale}x')
        log = run_log.read_text()
        stop = re.findall(r'^\[ee\] stopped after (\d+) frames, (\d+) cycles: (.+)$', log, re.M)
        required = (f'[gpu] internal scale: requested={scale} effective={scale} backend=GS/{selected["backend"]}',
                    f'[spu2] backend={args.spu2}', '[aot] vu1_interpreted_calls=0',
                    '[host-lifecycle] GS and surface destroyed on owner',
                    f'EXPLICIT_STOP: AOT GS/{selected["backend"]} returned result=0')
        if (len(stop) != 1 or stop[0][0] != '8' or int(stop[0][1]) <= 0 or
                stop[0][2] != 'frame limit reached' or any(marker not in log for marker in required)):
            raise RuntimeError('Final native run lacks its actual frame-limit stop, backend, AOT or owner teardown')
        assert_cached_inputs()
        final_runs.append({'scale': scale, 'frames': 8, 'cycles': int(stop[0][1]),
                           'stop': stop[0][2], 'log_SHA256': sha(run_log), 'cached_inputs_preserved': 5})
    boot = read_ram(ram, 'SMOK_000.00')
    with ram.open('rb') as data:
        data.seek(PIXEL_MAILBOX)
        if struct.unpack('<4I', data.read(16)) != (COLOR,) * 4:
            raise RuntimeError('Actual GS/VIF1 FIFO differs from the literal own pixels')
        data.seek(DISCOVERY_MAILBOX)
        if struct.unpack('<I', data.read(4))[0] != DISCOVERY_VALUE:
            raise RuntimeError('Discovered guest function did not execute')
        data.seek(VU_MAILBOX)
        if struct.unpack('<I', data.read(4))[0] != VU_VALUE:
            raise RuntimeError('Own VU1 integer side effect did not reach the EE mailbox')
    retained = {'RAM': compress_owned(ram)}
    # Calibrate the observation: without MSCAL, zero interpreted calls still
    # holds, but the literal VU result must disappear. Keep the positive profile.
    no_vu_iso = make_iso(invocation / 'No MSCAL.ISO', elf=fixture(run_vu=False))
    control_cli = cli.copy()
    control_cli[control_cli.index('--state-dir') + 1] = str(invocation / 'control-state')
    control = json.loads(bounded([*control_cli, 'build-gs', 'auto', str(args.source_archive.resolve()),
        '--iso', str(no_vu_iso), '--frames', '2', '--rounds', '3', '--spu2', args.spu2], invocation, env, 'no-MSCAL-build', 1200))
    control_game_id = control['build']['game_id']
    if control_game_id == game_id:
        raise RuntimeError('Different unregistered ELF revisions shared an artifact identity')
    control_origin = json.loads((Path(control['build']['runner']).parent / 'origin.json').read_text())
    if any(name.startswith('vu1/') for name in control_origin['aot_source']['discovery_files']):
        raise RuntimeError('No-MSCAL control unexpectedly recorded a VU program')
    no_vu_ram = invocation / 'no-MSCAL.ram'
    bounded([*control_cli, 'run', control_game_id, '--native-gs', '--headless', '--frames', '8', '--timeout', '30'],
            invocation, dict(env, PS2_DUMP=str(no_vu_ram)), 'no-MSCAL-run', 45)
    with no_vu_ram.open('rb') as data:
        data.seek(VU_MAILBOX)
        if struct.unpack('<I', data.read(4))[0] != 0:
            raise RuntimeError('VU side-effect control did not remove the observation')
    if receipt.read_bytes() != receipt_bytes:
        raise RuntimeError('Control build changed the positive profile')
    retained['no_MSCAL_RAM'] = compress_owned(no_vu_ram)
    direct = [str(artifact / 'ps2run'), selected['build']['elf'], '--disc', str(iso),
              '--memcard', str(invocation / 'own-card.ps2'), '--ntsc', '--frames', '8']
    state_env = dict(env, PS2_GS_RESOURCES=str(artifact / 'resources'), PS2_SCALE='1')
    if sys.platform == 'darwin':
        probe = invocation / 'gs-metal-unavailable.dylib'
        bounded(['clang++', '-std=c++20', '-dynamiclib', '-framework', 'Metal',
                 str(ROOT / 'tests/gs_metal_unavailable.mm'), '-o', str(probe)],
                invocation, env, 'metal-unavailable-build', 45)
        unavailable = direct.copy()
        unavailable[unavailable.index('--memcard') + 1] = str(invocation / 'no-metal-card.ps2')
        bounded(unavailable, invocation, dict(state_env, DYLD_INSERT_LIBRARIES=str(probe)),
                'metal-unavailable', 45, expected_exit=2)
        log = (invocation / 'metal-unavailable.stderr').read_text()
        for marker in ('[metal-probe] No enumerated devices.', '[metal-probe] No default device.',
                       'HOST_ERROR: No Metal Devices Available',
                       'EXPLICIT_STOP: AOT GS/metal exception at frame=0: GS session device creation failed'):
            if marker not in log:
                raise RuntimeError('Missing Metal initialization failure outcome: ' + marker)
        if '[ee] stopped after' in log:
            raise RuntimeError('Guest execution continued without a Metal device')
    paths = {}
    for name, stop, save, load in [('continuous', 8, 7, None), ('split', 6, 5, None), ('resumed', 8, 7, 'split'),
                                   ('terminal', 6, 6, None), ('terminal-resumed', 8, 7, 'terminal')]:
        target = invocation / (name + '.state')
        command = direct.copy()
        command[command.index('--frames') + 1] = str(stop)
        command += ['--save-state', f'{save}:{target}']
        if load:
            command += ['--load-state', str(paths[load])]
        bounded(command, invocation, state_env, name, 45)
        paths[name] = target
        if name == 'continuous':
            retained[name] = compress_owned(target)
    with gzip.open(retained['continuous']['file'], 'rb') as source_file:
        expected = hashlib.file_digest(source_file, 'sha256').hexdigest()
    if sha(paths['resumed']) != expected:
        raise RuntimeError('Whole resumed native machine state differs from continuous execution')
    if sha(paths['terminal-resumed']) != expected:
        raise RuntimeError('Whole state differs after a save exactly at halt and fresh-process load')
    for name in ('split', 'resumed', 'terminal', 'terminal-resumed'):
        retained[name] = compress_owned(paths[name])
    invalid_output = invocation / 'state-output-is-directory'
    invalid_output.mkdir()
    sentinel = invalid_output / 'previous-output.sentinel'
    sentinel.write_bytes(b'owned previous output\n')
    sentinel_hash = sha(sentinel)
    for when in (7, 8):
        name = 'state-write-error-' + str(when)
        log = execute_state_test(run_bounded, [*direct, '--save-state', f'{when}:{invalid_output}'],
                                 invocation, state_env, name, expected=1)
        for marker in ('[state] cannot save:', '[ee] stopped after 8 frames,',
                       '[host-lifecycle] GS and surface destroyed on owner',
                       f'EXPLICIT_STOP: AOT GS/{selected["backend"]} returned result=1'):
            if marker not in log:
                raise RuntimeError('Missing real snapshot failure outcome: ' + marker)
        if sha(sentinel) != sentinel_hash:
            raise RuntimeError('Owned prior output sentinel changed after failed save')
    stage = Path(selected['build']['build_log']).parent
    state_checker = build_state_checks(project if args.consumer_project else ROOT, invocation / 'state-request-build', stage, native_archive, state_env, bounded)
    api_report = check_state_matrix(state_checker,
        [selected['build']['elf'], '--disc', str(iso), '--memcard', str(invocation / 'api-card.ps2'),
         '--ntsc', '--frames', '8'], invocation / 'state-request-api', state_env, run_bounded)
    refusals = []
    def refuse(label, command, text):
        try:
            bounded(command, invocation, env, label, 30)
        except RuntimeError:
            if text not in (invocation / (label + '.stderr')).read_text():
                raise
        else:
            raise RuntimeError('Expected refusal: ' + label)
        if receipt.read_bytes() != receipt_bytes:
            raise RuntimeError('Failed operation changed selected native build')
        refusals.append(label)
    other = make_iso(invocation / 'other.iso', boot='OTHR_000.00')
    refuse('wrong-ISO', [*cli, 'build-gs', game_id, str(args.source_archive), '--iso', str(other)], 'does not match')
    owned_resource = artifact / 'resources' / next(iter(origin['vulkan_resource_files'] if sys.platform == 'linux' else origin['metal_resource_files']))
    original = owned_resource.read_bytes()
    resource_stat = owned_resource.stat()
    mode = stat.S_IMODE(resource_stat.st_mode)
    try:
        owned_resource.chmod(mode | stat.S_IWUSR)
        owned_resource.write_bytes(original + b'own changed resource')
        refuse('changed-resource', [*cli, 'verify', game_id, '--native-gs'], 'Native GS resource changed')
    finally:
        owned_resource.write_bytes(original)
        owned_resource.chmod(mode)
        os.utime(owned_resource, ns=(resource_stat.st_atime_ns, resource_stat.st_mtime_ns))
    bounded([*cli, 'verify', game_id, '--native-gs'], invocation, env, 'verify-retained', 30)
    origins = [p for p in (project / '.work/gs-wgpu/component').glob('*/origin.json') if sha(p) == origin['component_origin_sha256']]
    if len(origins) != 1:
        raise RuntimeError('Expected the one actual native GS component origin')
    component = json.loads(origins[0].read_text())
    native_states = check_native_states(origins[0].parent / 'build/adapter/ps2_reloaded_gs_state_checks',
        component['resource_directory'], invocation / 'native-states', env, bounded, component['native_state_checks_sha256'],
        alpha_test_fail=component['backend'] == 'metal' and 'tests/alpha_test_fail.inc' in component['inputs'])
    component_report = None
    if args.component_checks:
        if sys.platform != 'linux':
            raise RuntimeError('Component checks require native Vulkan on Linux')
        binary = origins[0].parent / 'build/adapter/ps2_reloaded_gs_vulkan_checks'
        bounded([sys.executable, str(ROOT / 'tests/shaderc_probe.py'), str(origins[0].parent / 'build/libshaderc_shared.so.1')], invocation, env, 'shaderc-CAPI', 30)
        component_report = bounded([str(binary), component['resource_directory']], invocation, env, 'original-GS-component', 120, cwd=invocation)
        if 'failures=0 backend=GSDeviceVK original_GS=1 guest_CPU=none' not in component_report:
            raise RuntimeError('Missing native GS component completion')
        print(component_report, end='')
    if args.virtual_window:
        if sys.platform != 'linux':
            raise RuntimeError('Only a virtual Linux window is allowed by this option')
        with x11(invocation, env) as window_env:
            for mode in ('normal', 'warm'):
                present_env = dict(window_env)
                if mode == 'warm':
                    present_env['PS2_GS_WARM_PIPELINES'] = '1'
                run_log = native_run_log(
                    [*cli, 'run', game_id, '--native-gs', '--frames', '8', '--timeout', '30'],
                    state, game_id, invocation, present_env, 'virtual-X11-' + mode)
                window_log = run_log.read_text()
                # The pinned SDL host retains this generic WebGPU label even
                # when attach_window is supplied by the native GS bridge.
                for expected in ('[window] presenting through WebGPU',
                                 '[ee] stopped after 8 frames,', '[aot] vu1_interpreted_calls=0',
                                 'backend=GS/vulkan', '[host-lifecycle] GS and surface destroyed on owner',
                                 'EXPLICIT_STOP: AOT GS/vulkan returned result=0'):
                    if expected not in window_log:
                        log_tail(run_log, 'X11 native host log')
                        raise RuntimeError('Missing actual X11/native GS proof: ' + expected)

                target = invocation / ('X11-terminal-' + mode + '.state')
                name = 'X11-terminal-' + mode
                window_state_log = execute_state_test(run_bounded,
                    [*direct, '--window', '--save-state', f'8:{target}'], invocation, present_env, name)
                for marker in ('[window] presenting through WebGPU', 'backend=GS/vulkan',
                               '[aot] vu1_interpreted_calls=0', '[state] saved frame 8 to ',
                               '[ee] stopped after 8 frames,',
                               '[host-lifecycle] GS and surface destroyed on owner',
                               'EXPLICIT_STOP: AOT GS/vulkan returned result=0'):
                    if marker not in window_state_log:
                        log_tail(invocation / (name + '.stderr'), 'X11 terminal-save log')
                        raise RuntimeError('Missing virtual X11 terminal-save proof: ' + marker)
                retained['X11-terminal-' + mode] = compress_owned(target)
    cli_option_effects = None
    if args.cli_options:
        cli_option_effects = check_consumer_cli_options(project, invocation, env, args.cli.resolve(),
                                                        args.source_archive.resolve(), game_id)
    assert_cached_inputs()
    if bootstrap_frozen != {path: (sha(path), path.stat().st_mtime_ns) for path in bootstrap_frozen}:
        raise RuntimeError('Mac direct ISO proof changed the original bootstrap compilers')
    if sha(iso) != iso_hash or normal.exists():
        raise RuntimeError('Direct integration changed its input or ordinary build state')
    report = {'format': 1, 'passed': True, 'host_os': sys.platform, 'host_arch': platform.machine(),
        'backend': selected['backend'], 'spu2': args.spu2, 'origin_format': origin['format'],
              'software_vulkan_icd': env.get('VK_ICD_FILENAMES') if sys.platform == 'linux' else None,
        'origin_SHA256': sha(artifact / 'origin.json'), 'ISO_SHA256': iso_hash, 'boot': boot,
        'actual_ISO_to_Rust_to_AOT_to_native_GS': True, 'ordinary_receipt_absent': True,
        'doctor': doctor_report,
        'extracted_consumer_without_checkout_links': bool(args.consumer_project),
        'extracted_CLI_option_effects': cli_option_effects,
        'cached_native_inputs': frozen, 'final_public_runs': final_runs,
        'generic_profile_without_manifest': True, 'game_id': game_id, 'control_game_id': control_game_id,
        'indirect_entry_discovered': DISCOVERED_ENTRY, 'VU_recordings': len(recordings),
        'VU_interpreted_calls_in_final_runs': 0, 'literal_FIFO_pixels': [COLOR] * 4,
        'VU_literal_effect': VU_VALUE, 'no_MSCAL_effect_control': 0,
        'whole_resumed_state_equal': True, 'whole_terminal_resumed_state_equal': True,
        'CLI_save_failure_result_checked': True, 'state_request_API': api_report,
        'metal_unavailable_checked': sys.platform == 'darwin',
        'native_large_state': native_states,
        'X11_terminal_save_modes': ['normal', 'warm'] if args.virtual_window else [],
        'retained': retained, 'refusals': refusals,
        'component_checked': component_report is not None, 'virtual_window_checked': args.virtual_window,
        'X11_window_modes': ['normal', 'warm'] if args.virtual_window else [],
        'X11_server_process': json.loads((invocation / 'X11-server-process.json').read_text()) if args.virtual_window else None,
        'physical_audio_window_GPU_FPS_or_game_acceptance': False, 'goal_complete': False}
    (invocation / 'result.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'result': str(invocation / 'result.json'), **report}, indent=2))


if __name__ == '__main__':
    main()
