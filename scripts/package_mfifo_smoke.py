#!/usr/bin/env python3
"""Check the owned indirect MFIFO fixture through an installed native GS package."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
from ee_fixture import read_mailbox
from gs_incremental_smoke import json_result
from native_test_process import windows_job
from package_common import digest, package_member
from package_framework import native_platform, verify
from synthetic import make_iso
from vif_mfifo_fixture import indirect_fixture

REFERENCE = 'tests/fixtures/vif-mfifo-indirect-reference.json'
FRAMES, CYCLES = 2, 11796482


def observe(text, layout, expected, *, backend, scale, card):
    stops = re.findall(r'^\[ee\] stopped after (\d+) frames, (\d+) cycles: (.+)$', text, re.M)
    cards = re.findall(r'^\[mc\] card in slot 1: (.+)$', text, re.M)
    counters = re.findall(rf'^\[GS/{backend}\] frames=\d+ qwords=\d+ primitives=\d+ host_errors=(\d+)$',
                          text, re.M)
    required = (f'internal scale: requested={scale} effective={scale} backend=GS/{backend}',
                '[spu2] backend=web-recomp', '[host-lifecycle] GS and surface destroyed on owner',
                f'EXPLICIT_STOP: AOT GS/{backend} returned result=0')
    if (stops != [(str(FRAMES), str(CYCLES), 'frame limit reached')] or not counters or
            any(int(errors) for errors in counters) or len(cards) != 1 or Path(cards[0]).resolve() != card or
            any(marker not in text for marker in required) or
            any(marker in text for marker in ('HOST_ERROR:', 'UNSUPPORTED_HOST_CALL:', 'no translated code'))):
        raise RuntimeError(f'MFIFO {scale}x did not complete its expected native run')
    result = {'scale': scale, 'frames': FRAMES, 'cycles': CYCLES, 'reason': 'frame limit reached'}
    if backend == 'direct3d12':
        adapters = re.findall(r'^\[GS/direct3d12-adapter\] flags=(\d+) '
                              r'adapter_luid=([0-9a-f]{8}:[0-9a-f]{8}) device_luid=([0-9a-f]{8}:[0-9a-f]{8})$',
                              text, re.M)
        if len(adapters) != 1 or not int(adapters[0][0]) & 2 or adapters[0][1] != adapters[0][2]:
            raise RuntimeError('MFIFO did not run on the requested software D3D12 adapter')
        result['WARP'] = {'flags': int(adapters[0][0]), 'device_luid': adapters[0][2]}
    actual = read_mailbox(text, layout, FRAMES)
    if actual != expected:
        mismatches = sum(left != right for left, right in zip(actual, expected, strict=True))
        raise RuntimeError(f'MFIFO {scale}x mailbox differs in {mismatches}/{len(expected)} bytes')
    return {**result, 'mailbox_bytes': len(actual), 'mailbox_SHA256': hashlib.sha256(actual).hexdigest()}


def prepare_fixture(project, work):
    reference = json.loads(package_member(project, REFERENCE).read_text(encoding='utf-8'))
    evidence = json.loads(package_member(project, reference['provenance']['evidence']).read_text(encoding='utf-8'))
    elf, layout = indirect_fixture()
    expected = struct.pack(f'<{layout["bytes"] // 4}I', *(int(word, 16) for word in reference['mailbox_words']))
    if (layout != reference['layout'] or hashlib.sha256(elf).hexdigest() != reference['elf_sha256'] or
            hashlib.sha256(expected).hexdigest() != reference['mailbox_sha256']):
        raise RuntimeError('MFIFO fixture differs from the packaged reference')
    iso = make_iso(work / "MFIFO d'Ação.ISO", elf=elf)
    if digest(iso) != evidence['fixture']['iso_sha256']:
        raise RuntimeError('MFIFO ISO differs from the recorded owned fixture')
    iso.chmod(0o444)
    return iso, layout, expected, reference['elf_sha256']


def qualify(project, work, supervisor):
    metadata = verify(project, installed=True)
    platform = native_platform()
    if metadata['platform'] != platform or not metadata.get('native_gs'):
        raise RuntimeError('MFIFO verification requires an installed native GS package for this host')
    gs = metadata['native_gs']
    backend = gs['backend']
    launcher = package_member(project, metadata.get('launcher', 'bin/ps2-reloaded'))
    archive = package_member(project, gs['source_archive'])
    default = gs['default_backend_changed']
    windows = platform == 'windows-x86_64'
    if windows != bool(supervisor):
        raise ValueError('Provide the native Job adapter only for Windows')
    state = work / 'state'
    work.mkdir(parents=True, exist_ok=False)
    iso, layout, expected, elf_sha = prepare_fixture(project, work)
    env = {key: value for key, value in os.environ.items()
           if not key.upper().startswith(('PS2_', 'SDL_', 'DYLD_', 'LD_', 'VK_', 'MESA_'))
           and key.upper() != 'PS2RECOMP_PROJECT'}
    env.update(REA_NO_FETCH='1', PYTHONDONTWRITEBYTECODE='1', PYTHONUTF8='1',
               SDL_AUDIODRIVER='dummy', PS2_GS='off', PS2_VU_JIT='0')
    if windows:
        env['PS2_GS_ADAPTER'] = 'warp'
    if backend == 'vulkan':
        icds = list(Path('/usr/share/vulkan/icd.d').glob('lvp_icd.*.json'))
        if len(icds) != 1:
            raise RuntimeError('A unique installed Lavapipe ICD is required for the package proof')
        env['VK_ICD_FILENAMES'] = str(icds[0])
    command = [str(launcher), '--project', str(project), '--state-dir', str(state)]

    def call(label, args, timeout=45, *, extra=None):
        environment = {**env, **(extra or {})}
        if windows:
            process, output = windows_job(supervisor, label, [*command, *args], work, work, environment, timeout)
            (work / (label + '-process.json')).write_text(json.dumps(process, indent=2) + '\n')
            if process.get('exit') != 0:
                raise RuntimeError(f'{label}: Windows command failed: {output[-2000:]}')
            return output
        from ee_reference_smoke import bounded
        output = bounded([*command, *args], work, environment, label, timeout, cwd=work)
        process = json.loads((work / (label + '-process.json')).read_text())
        if process['reaped'] is not True or process['group_absent'] is not True or process['forced_kill']:
            raise RuntimeError(f'{label}: process tree did not close cleanly')
        return output

    game = json_result(call('inspect-own', ['inspect', str(iso)]))['game_id']
    build = ['build', str(iso)] if default else ['build-gs', 'auto', str(archive), '--iso', str(iso)]
    if windows and not default:
        deps = package_member(project, gs['dependency_archives'], directory=True)
        build += ['--dependency-archives', str(deps)]
    selected = json_result(call('build-owned-mfifo', [*build, '--frames', '2', '--rounds', '1'], timeout=360))
    artifact = selected['build']
    receipt = state / 'games' / game / 'build-gs.json'
    runner = Path(artifact['runner']).resolve(strict=True)
    origin = runner.with_name('origin.json')
    stage = Path(artifact['build_log']).parent
    dmac = stage / 'runtime/src/dmac.cpp'
    saves = state / 'saves' / game / elf_sha
    if (selected != json.loads(receipt.read_text(encoding='utf-8')) or selected['backend'] != backend or
            selected['spu2'] != 'web-recomp' or Path(artifact['source']).resolve() != iso.resolve() or
            Path(artifact['save_dir']).resolve() != saves or artifact['elf_sha256'] != elf_sha or
            digest(runner) != artifact['executable_sha256'] or digest(origin) != selected['origin_sha256'] or
            digest(dmac) != json.loads(origin.read_text(encoding='utf-8'))['stage_files']['runtime/src/dmac.cpp'] or
            receipt.with_name('build.json').exists()):
        raise RuntimeError('Packaged CLI did not bind the expected MFIFO native artifact')
    card = saves / 'card.ps2'
    saves.mkdir(parents=True, exist_ok=True)
    with card.open('xb') as output:
        output.write(b'\xff' * (528 * 16384))  # Erased, owned card with spare bytes.
    protected = {path: (digest(path), path.stat().st_mtime_ns) for path in
                 (iso, card, receipt, runner, origin, dmac, launcher)}
    profile = [] if default else ['--native-gs']
    call('verify-native-cache', ['verify', game, *profile], timeout=90)
    observations = []
    for scale in (1, 2):
        label = f'reopen-{scale}x'
        peek = f'{layout["mailbox"]:x},{layout["bytes"]:x}'
        stdout = call(label, ['run', game, *profile, '--headless', '--frames', str(FRAMES),
                              '--scale', str(scale), '--timeout', '30'], extra={'PS2_PEEK': peek})
        [log_name] = re.findall(r'^Process exited\. Log: (.+)$', stdout, re.M)
        log = Path(log_name).resolve(strict=True)
        if log.parent != (state / 'logs').resolve(strict=True):
            raise RuntimeError('MFIFO run returned a log outside its own state')
        copied = work / (label + '-runtime.log')
        shutil.copyfile(log, copied)
        observation = observe(copied.read_text(encoding='utf-8'), layout, expected, backend=backend,
                              scale=scale, card=card)
        observations.append({**observation, 'log_SHA256': digest(copied)})
        if protected != {path: (digest(path), path.stat().st_mtime_ns) for path in protected}:
            raise RuntimeError('MFIFO replay changed its ISO, card, native cache or launcher')
    if verify(project, installed=True) != metadata:
        raise RuntimeError('MFIFO proof changed the installed package inventory')
    result = {'passed': True, 'platform': platform, 'backend': backend, 'package_native_default': default,
              'package_revision': metadata['source_commit'], 'launcher_SHA256': digest(launcher),
              'proof_script_SHA256': digest(Path(__file__)), 'ISO_SHA256': digest(iso), 'ELF_SHA256': elf_sha,
              'runner_SHA256': digest(runner), 'dmac_source_SHA256': digest(dmac), 'observations': observations}
    (work / 'result.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, required=True, help='Extracted native GS package')
    parser.add_argument('--work', type=Path, required=True, help='Fresh owned output directory')
    parser.add_argument('--supervisor', type=Path, help='Existing Windows native Job adapter')
    args = parser.parse_args()
    qualify(args.project.resolve(), args.work.resolve(), args.supervisor.resolve() if args.supervisor else None)
