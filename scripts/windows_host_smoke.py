#!/usr/bin/env python3
"""Own inputs and strict observations for the native Windows AOT host proof."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
from synthetic import make_iso
from native_gs_iso_fixture import fixture, COLOR, PIXEL_MAILBOX, DISCOVERED_ENTRY, DISCOVERY_MAILBOX, DISCOVERY_VALUE, VU_MAILBOX, VU_VALUE
from boot_identity_fixture import read_ram


def sha(path):
    with Path(path).open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def prepare(directory):
    directory.mkdir(parents=True, exist_ok=False)
    iso = make_iso(directory / "Jogos d'Ação" / 'Own.ISO', elf=fixture())
    control = make_iso(directory / "Jogos d'Ação" / 'No VU.ISO', elf=fixture(run_vu=False))
    for path in (iso, control):
        path.chmod(0o444)
    result = {'ISO': str(iso), 'control_ISO': str(control),
              'ISO_SHA256': sha(iso), 'control_ISO_SHA256': sha(control)}
    (directory / 'inputs.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    return result


def verify(directory, mode):
    inputs = json.loads((directory / 'inputs.json').read_text(encoding='utf-8'))
    state = directory / ("Estado d'Ação " + mode)
    proof = json.loads((state / 'native-result.json').read_text(encoding='utf-8'))
    if (proof['format'] != 2 or proof['passed'] is not True or
        proof['public_direct_ISO_flow_qualified'] is not True or proof['full_public_Windows_CLI_qualified'] is not False):
        raise ValueError('Unexpected Windows host proof scope')
    if proof['physical_AV_GPU_input_FPS_or_game_acceptance'] is not False:
        raise ValueError('Synthetic host proof cannot qualify physical AV or games')
    built, receipt = proof['built'], proof['receipt']
    origin = json.loads(Path(built['origin']).read_text(encoding='utf-8'))
    control_origin = json.loads(Path(proof['control']['origin']).read_text(encoding='utf-8'))
    source = origin['aot_source']
    if built['backend'] != 'direct3d12' or origin['format'] != 2 or source['kind'] != 'direct-iso':
        raise ValueError('Original direct ISO builder was not exercised')
    if receipt['host_os'] != 'windows' or receipt['host_arch'] != 'x86_64':
        raise ValueError('Native Windows guest host was not built')
    if not receipt['game_id'].startswith('ps2-smok-000-00-') or receipt['game_id'] == proof['control_receipt']['game_id']:
        raise ValueError('Unregistered revisions did not get independent generic profiles')
    if receipt['runner'] != built['runner'] or sha(built['runner']) != receipt['executable_sha256']:
        raise ValueError('Final native executable differs from its receipt')
    stage = Path(built['log']).parent
    for name, descriptor, selected_receipt in [('own', built, receipt), ('no-VU', proof['control'], proof['control_receipt'])]:
        selected = json.loads((state / ('selected-' + name + '.json')).read_text(encoding='utf-8'))
        registered = state / 'games' / selected_receipt['game_id'] / 'build-gs.json'
        if (selected != json.loads(registered.read_text(encoding='utf-8')) or selected['build'] != selected_receipt or
            selected['backend'] != 'direct3d12' or selected['spu2'] != mode):
            raise ValueError('Public CLI result differs from the selected registered artifact: ' + name)
        if Path(descriptor['runner']).parent.parent != state / 'native-gs' / 'artifacts':
            raise ValueError('Own proof bypassed the registered executable: ' + name)
        output = (state / ('cli-build-' + name + '.log')).read_text(encoding='utf-8')
        start = 0 if output.startswith('{') else output.find('\n{') + 1
        progress = 'Recompiling ' + selected_receipt['game_id'] + ' with native GS/direct3d12. Log: '
        if (start < 0 or json.loads(output[start:]) != selected or
            progress + descriptor['log'] not in output):
            raise ValueError('Missing actual public build result: ' + name)
    frozen = proof['frozen_cache']
    expected_frozen = {Path(built['runner']), Path(receipt['elf']), Path(built['origin']),
                       stage / 'b' / 'ps2game.lib', state / 'games' / receipt['game_id'] / 'build-gs.json'}
    actual_frozen = {Path(name) for name in frozen}
    if len(frozen) != 5 or len(actual_frozen) != 5 or actual_frozen != expected_frozen:
        raise ValueError('Incomplete selected artifact/AOT cache preservation inventory: '
                         + repr({'actual': sorted(frozen), 'expected': sorted(str(p) for p in expected_frozen)}))
    for filename, (digest, modified_ns) in frozen.items():
        if sha(filename) != digest or Path(filename).stat().st_mtime_ns != modified_ns:
            raise ValueError('Cached artifact bytes or modification time changed: ' + filename)
    if proof['integrity_controls'] != ['runner', 'origin', 'HLSL']:
        raise ValueError('Incomplete actual public integrity controls')
    for label, reason in [('runner', 'Runner SHA-256 differs from the build receipt'),
                          ('origin', 'Native GS origin hash changed'), ('HLSL', 'Native GS resource changed:')]:
        if reason not in (state / ('refuse-' + label + '.log')).read_text(encoding='utf-8'):
            raise ValueError('Public integrity control refused for another reason: ' + label)
    if ('require --dependency-archives' not in (state / 'missing-dependencies.log').read_text(encoding='utf-8') or
        proof['missing_dependency_stages_before'] != proof['missing_dependency_stages_after']):
        raise ValueError('Missing dependency option reached native staging')
    interrupted_stage = Path(proof['interrupted_stage'])
    if (proof['interrupted_native_preparation_observed'] is not True or interrupted_stage == stage or
        not (interrupted_stage / 'native-host.cmake').is_file() or
        interrupted_stage.parent != stage.parent or not (state / 'cli-interrupted-build.log').is_file()):
        raise ValueError('Owned interrupted build did not reach its own actual native preparation')
    for label in ('before', 'after'):
        if 'hashes and native architecture verified' not in (state / ('cli-verify-' + label + '.log')).read_text(encoding='utf-8'):
            raise ValueError('Public verification was not exercised: ' + label)
    if proof['cached_default_scale'] != 1 or not Path(proof['public_CLI']).is_file():
        raise ValueError('Missing actual public CLI/default-scale observation')
    option_explicit = json.loads((state / 'option-project-explicit.log').read_text(encoding='utf-8'))
    option_environment = json.loads((state / 'option-project-environment.log').read_text(encoding='utf-8'))
    if (option_explicit != option_environment or option_explicit['game_id'] != receipt['game_id'] or
            option_explicit['sha256'] != inputs['ISO_SHA256'] or
            any((state / name).exists() for name in ('option-state-must-remain-absent', 'project-must-remain-absent'))):
        raise ValueError('Public project controls disagree or created state')
    rejected_options = {
        'unbounded': 'Headless runs need --frames',
        'zero-frames': 'Frame and time limits must be positive',
        'zero-timeout': 'Frame and time limits must be positive',
        'zero-scale': "for '--scale <SCALE>'",
        'nine-scale': "for '--scale <SCALE>'",
        **dict.fromkeys(('zero-discovery-frames', 'zero-rounds', 'too-many-rounds'),
                        'Exploration needs positive frames and 1–32 rounds'),
    }
    for label, reason in rejected_options.items():
        if reason not in (state / ('option-' + label + '.log')).read_text(encoding='utf-8'):
            raise ValueError('Public CLI refused the Windows option for another reason: ' + label)
    game = stage / 'games' / receipt['game_id']
    if DISCOVERED_ENTRY not in {int(v, 16) for v in (game / 'entries.txt').read_text(encoding='utf-8').split()}:
        raise ValueError('Indirect function discovery was not exercised')
    recordings = list((game / 'vu1').glob('*.bin'))
    if len(recordings) != 1 or not any(name.startswith('vu') and name.endswith('.cpp') for name in source['generated_files']):
        raise ValueError('Original VU recording/code generator was not exercised')
    if source['discovery_files']['vu1/' + recordings[0].name] != sha(recordings[0]):
        raise ValueError('Original VU recording provenance differs')
    if any(name.startswith('vu1/') for name in control_origin['aot_source']['discovery_files']):
        raise ValueError('No-MSCAL control recorded a VU program')
    for field in ('ISO', 'control_ISO'):
        if sha(inputs[field]) != inputs[field + '_SHA256']:
            raise ValueError('Own readonly source changed')
    boot = read_ram(proof['RAM'], 'SMOK_000.00')
    with Path(proof['RAM']).open('rb') as ram:
        for address, values in [(PIXEL_MAILBOX, (COLOR,) * 4), (DISCOVERY_MAILBOX, (DISCOVERY_VALUE,)), (VU_MAILBOX, (VU_VALUE,))]:
            ram.seek(address)
            if struct.unpack('<' + 'I' * len(values), ram.read(4 * len(values))) != values:
                raise ValueError('Literal CPU/VIF/GS FIFO/VU observation differs')
    with Path(proof['control_RAM']).open('rb') as ram:
        ram.seek(VU_MAILBOX)
        if struct.unpack('<I', ram.read(4))[0] != 0:
            raise ValueError('No-MSCAL control did not remove the VU effect')
    expected_format = 53 if mode == 'pcsx2' else 52
    states = {name: sha(path) for name, path in proof['states'].items()}
    if not states['continuous'] == states['resumed'] == states['terminal-resumed'] == proof['whole_state_SHA256']:
        raise ValueError('Whole fresh-process snapshot does not match continuous execution')
    for path in proof['states'].values():
        with Path(path).open('rb') as stream:
            header = stream.read(12)
        if header[:8] != b'PS2STATE' or struct.unpack_from('<I', header, 8)[0] != expected_format:
            raise ValueError('Wrong actual Windows snapshot family')
    adapter_pattern = r'\[GS/direct3d12-adapter\] flags=(\d+) adapter_luid=([0-9a-f:]+) device_luid=([0-9a-f:]+)'
    adapter_luids = set()
    execution_observations = {}
    public_runs = ('run-1x', 'run-2x', 'run-3x', 'window', 'window-warm', 'cached-default', 'no-VU')
    for label in (*public_runs, 'continuous', 'split', 'resumed', 'terminal', 'terminal-resumed'):
        log = (state / (label + '.log')).read_text(encoding='utf-8')
        frames = {'cached-default': 1, 'run-2x': 5, 'run-3x': 1, 'split': 6, 'terminal': 6}.get(label, 8)
        scale = {'run-2x': 2, 'run-3x': 3}.get(label, 1)
        scales = re.findall(r'^\[gpu\] internal scale: requested=(\d+) effective=(\d+) backend=(.+)$', log, re.M)
        stops = re.findall(r'^\[ee\] stopped after (\d+) frames, (\d+) cycles: (.+)$', log, re.M)
        if scales != [(str(scale), str(scale), 'GS/direct3d12')]:
            raise ValueError('Native Windows internal scale differs: ' + label)
        if len(stops) != 1 or int(stops[0][0]) != frames or int(stops[0][1]) <= 0 or stops[0][2] != 'frame limit reached':
            raise ValueError('Native Windows EE frame limit/stop differs: ' + label)
        if re.findall(r'^\[spu2\] backend=(.+)$', log, re.M) != [mode]:
            raise ValueError('Native Windows SPU2 differs: ' + label)
        if label in public_runs:
            cli_log = (state / ('cli-' + label + '.log')).read_text(encoding='utf-8')
            native_paths = re.findall(r'^Process exited\. Log: (.+)$', cli_log, re.M)
            if len(native_paths) != 1 or Path(native_paths[0]).read_bytes() != (state / (label + '.log')).read_bytes():
                raise ValueError('Public launch result differs from its actual native log: ' + label)
        execution_observations[label] = {'frames': frames, 'cycles': int(stops[0][1]),
                                         'reason': stops[0][2], 'requested_scale': scale, 'effective_scale': scale}
        matches = re.findall(adapter_pattern, log)
        if len(matches) != 1 or not int(matches[0][0]) & 2 or matches[0][1] != matches[0][2]:
            raise ValueError('Original GS did not report the actual software adapter/device LUID')
        adapter_luids.add(matches[0][1])
        if 'vu1_interpreted_calls=0' not in log or 'EXPLICIT_STOP: AOT GS/direct3d12 returned result=0' not in log:
            raise ValueError('Missing VU AOT or actual normal stop')
        if label.startswith('window') and ('[window] presenting through WebGPU' not in log or
            '[windows-host] video=windows audio=dummy device=1 frequency=48000 channels=2' not in log):
            raise ValueError('Actual Win32 window/dummy SDL output was not exercised')
    if len(adapter_luids) != 1:
        raise ValueError('Software adapter changed between own runs')
    deadline = proof['native_deadline']
    deadline_log = Path(deadline['runner_log'])
    if (deadline['seconds'] != 5 or deadline['frame_cap'] != 1_000_000 or deadline['cli_exit'] != 1 or
            deadline['owned_job_closed'] is not True or
            not 0 < deadline['runner_ready_millis'] < deadline['elapsed_millis'] or
            not 5000 <= deadline['elapsed_millis'] < 17000 or
            deadline_log.resolve().parent != (state / 'logs').resolve()):
        raise ValueError('Missing bounded live Windows deadline observation or Job completion')
    deadline_cli = (state / 'option-deadline.log').read_text(encoding='utf-8')
    deadline_runner = deadline_log.read_text(encoding='utf-8', errors='replace')
    adapters = re.findall(adapter_pattern, deadline_runner)
    if (f'Running {receipt["game_id"]}. Log: {deadline_log}' not in deadline_cli or
            'Windows process failed; log:' not in deadline_cli or
            'Process stopped (interrupted or time limit reached)' not in deadline_cli or
            'Process exited. Log:' in deadline_cli or '[ee] stopped after ' in deadline_runner or
            'EXPLICIT_STOP:' in deadline_runner or
            '[GS/direct3d12] experimental AOT host ready;' not in deadline_runner or
            len(adapters) != 1 or not int(adapters[0][0]) & 2 or
            adapters[0][1] != adapters[0][2] or adapters[0][1] not in adapter_luids):
        raise ValueError('Deadline used the wrong runner/adapter or its natural stop was reached')
    cards = proof['memory_card_checks']
    modes = ['new', 'persist', 'reopen', 'retry', 'replace-failure', 'hardlink', 'shutdown', 'shutdown-failure', 'truncated']
    if set(cards['cases']) != set(modes) or cards['POSIX_partial_write_case_qualified'] is not False:
        raise ValueError('Incomplete real Windows SIO2/storage coverage')
    if cards['fixture_SHA256'] != sha(ROOT / 'tests/memory_card.cpp'):
        raise ValueError('SIO2 test source differs')
    card_hashes = {}
    for label in modes:
        card_log = Path(cards['cases'][label]).read_text(encoding='utf-8')
        if '[memory-card] ' + label + ' passed:' not in card_log:
            raise ValueError('Missing real SIO2 result: ' + label)
        card_dir = state / 'cards' / ('persist' if label == 'reopen' else label)
        card = card_dir / "Card d'Ação.ps2"
        data = card.read_bytes()
        initial = 0xFF if label == 'new' else 0xA5
        expected = bytearray([initial]) * (64 if label == 'truncated' else 8650752)
        if label not in ('truncated', 'shutdown-failure'):
            expected[7 * 528:7 * 528 + 128] = bytes([0x3C]) * 128
        if data != expected or list(card_dir.glob('*.pending-*')):
            raise ValueError('Whole Windows card or temporary cleanup differs: ' + label)
        card_hashes[label] = sha(card)
        if label == 'hardlink':
            if (card_dir / 'Original preserved.ps2').read_bytes() != bytes([0xA5]) * 8650752:
                raise ValueError('Windows replacement changed original hardlink')
    result = {'format': 2, 'passed': True, 'backend': 'direct3d12', 'host_arch': 'x86_64', 'SPU2': mode,
              'actual_ISO_to_original_EE_VU_AOT_to_GSDevice12': True,
              'boot': boot, 'generic_profiles_without_title_manifest': [receipt['game_id'], proof['control_receipt']['game_id']],
              'literal_FIFO_pixels': [COLOR] * 4, 'indirect_entry_discovered': DISCOVERED_ENTRY,
              'VU_recordings': 1, 'VU_literal_effect': VU_VALUE, 'no_MSCAL_control': 0,
              'final_VU_interpreted_calls': 0, 'snapshot_format': expected_format,
              'whole_state_continuation_equal': True, 'whole_terminal_resume_equal': True, 'raw_state_SHA256': states,
              'native_Win32_dummy_audio_modes': proof['native_Win32_modes'], 'actual_software_adapter_LUID': next(iter(adapter_luids)),
              'native_execution_observations': execution_observations,
              'public_CLI_options': {'project_choices': ['environment', 'explicit-precedence'],
                                     'rejected_bounds': sorted(rejected_options),
                                     'cached_frame_limits': [1, 5, 8], 'deadline': deadline},
              'readonly_inputs_unchanged': True, 'memory_card_SIO2_cases': modes, 'whole_card_SHA256': card_hashes,
              'Windows_card_storage_qualified': True, 'physical_or_retail_game_save_load_qualified': False,
              'public_direct_ISO_flow_qualified': True, 'public_CLI_SHA256': sha(proof['public_CLI']),
              'public_registered_artifacts_verified': True, 'public_integrity_controls': proof['integrity_controls'],
              'missing_dependencies_refused_before_staging': True,
              'owned_interrupted_native_preparation_observed': True, 'selected_artifact_and_AOT_cache_files_unchanged': len(frozen),
              'cached_default_scale': 1,
              'full_public_Windows_CLI_qualified': False,
              'physical_AV_input_GPU_FPS_or_game_acceptance': False, 'goal_complete': False}
    (state / 'result.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['prepare', 'verify'])
    parser.add_argument('directory', type=Path)
    parser.add_argument('--spu2', choices=['web-recomp', 'pcsx2'], default='web-recomp')
    args = parser.parse_args()
    result = prepare(args.directory) if args.action == 'prepare' else verify(args.directory, args.spu2)
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
