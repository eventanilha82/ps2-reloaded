#!/usr/bin/env python3
"""Own integration caller for native runtime state-request completion."""
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import sys


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def execute(bounded, command, directory, env, name, timeout=45, expected=0):
    try:
        bounded(command, directory, env, name, timeout)
    except RuntimeError:
        receipt = directory / (name + '-process.json')
        if not receipt.is_file():
            raise
        p = json.loads(receipt.read_text())
        if expected == 0 or p.get('exit') != expected or not p.get('reaped') or not p.get('group_absent') or p.get('forced_kill'):
            raise
    p = json.loads((directory / (name + '-process.json')).read_text())
    if p['exit'] != expected or not p['reaped'] or not p['group_absent'] or p['forced_kill']:
        log = (directory / (name + '.stderr')).read_text()
        raise RuntimeError('Incorrect state-test stop: ' + name + '\n' + log[-4000:])
    return (directory / (name + '.stderr')).read_text()


def build_checks(root, directory, stage, native_archive, env, bounded):
    directory.mkdir()
    env = dict(env, PATH=os.pathsep.join([str(root / '.tools/python/bin'), str(root / '.tools/native/bin'), '/opt/homebrew/bin', '/usr/local/bin', env.get('PATH', '')]))
    source = directory / 'state_request_test.cpp'
    shutil.copyfile(root / 'tests/state_requests.cpp', source)
    driver = root / 'native/gs_wgpu/runtime'
    host = stage / 'host/main.cpp'
    wrapper = f"""cmake_minimum_required(VERSION 3.20)
project(ps2_state_request_checks LANGUAGES C CXX)
add_subdirectory([[{driver}]] native)
set_source_files_properties([[{host}]] DIRECTORY [[{driver}]]
    PROPERTIES COMPILE_DEFINITIONS main=ps2_reloaded_original_aot_main)
target_sources(ps2run_gs PRIVATE [[{source}]])
"""
    (directory / 'CMakeLists.txt').write_text(wrapper)
    build = directory / 'build'
    bounded(['cmake', '-C', str(stage / 'native-host.cmake'), '-S', str(directory), '-B', str(build),
             '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_CXX_COMPILER=clang++',
             '-DPS2_RELOADED_GAME_GENERATED=', '-DPS2_RELOADED_GAME_AOT=' + str(native_archive)],
            directory, env, 'configure', 60)
    bounded(['cmake', '--build', str(build), '--target', 'ps2run_gs', '--parallel', '4'],
            directory, env, 'build', 240)
    executable = build / 'native/ps2run_gs'
    if sys.platform == 'darwin':
        bounded(['/usr/bin/codesign', '--force', '--sign', '-', str(executable)], directory, env, 'sign', 30)
    (directory / 'build-result.json').write_text(json.dumps({
        'executable': str(executable), 'executable_SHA256': sha(executable),
        'test_source_SHA256': sha(source), 'stage_system_SHA256': sha(stage / 'runtime/src/system.cpp'),
        'AOT_archive_SHA256': sha(native_archive), 'test_only_wrapper': True,
    }, indent=2) + '\n')
    return executable


def check_matrix(executable, host_args, directory, env, bounded):
    directory.mkdir()
    invalid = directory / 'output-is-directory'
    invalid.mkdir()
    sentinel = invalid / 'preserved.sentinel'
    sentinel.write_bytes(b'owned output sentinel\n')
    sentinel_sha = sha(sentinel)
    bad = directory / 'bad-input.state'
    bad.write_bytes(b'own malformed snapshot\n')
    cases = [('save-early', str(directory / 'early.state'), 0),
             ('save-tail', str(directory / 'tail.state'), 0),
             ('load-tail', str(bad), 0), ('save-error-tail', str(invalid), 1),
             ('bad-load', str(bad), 1), ('contended-tail', os.devnull, 0)]
    cases += [('closing-race', os.devnull, 0)] * 12
    results = []
    for i, (mode, path, expected) in enumerate(cases):
        args = [str(executable), mode, path, *host_args]
        skipped = directory / 'must-not-save.state'
        if mode == 'bad-load':
            args += ['--save-state', '6:' + str(skipped)]
        name = mode + '-' + str(i)
        log = execute(bounded, args, directory, env, name, expected=expected)
        match = re.search(r'STATE_REQUEST_TEST mode=(\S+) accepted=(\d+) rejected=(\d+) completed=(\d+) loading=(-?\d+) success=(-?\d+) reentry=(-?\d+) post_accepted=(\d+) runtime_result=(\d+) passed=(\d+)', log)
        if not match or match[1] != mode or match[10] != '1':
            raise RuntimeError('Missing successful state API result: ' + name + '\n' + log[-4000:])
        backend = 'metal' if sys.platform == 'darwin' else 'vulkan'
        if '[host-lifecycle] GS and surface destroyed on owner' not in log or f'EXPLICIT_STOP: AOT GS/{backend} returned result={expected}' not in log:
            raise RuntimeError('State API owner teardown/result missing: ' + name + '\n' + log[-4000:])
        if skipped.exists() or sha(sentinel) != sentinel_sha:
            raise RuntimeError('Invalid state/output was overwritten: ' + name)
        if mode in ('save-early', 'save-tail') and ('[state] saved frame ' + ('6' if mode == 'save-early' else '8')) not in log:
            raise RuntimeError('Missing actual deferred snapshot: ' + name)
        if mode == 'load-tail' and '[state] load canceled: emulation stopped' not in log:
            raise RuntimeError('Queued terminal load was not explicitly canceled')
        if mode == 'save-error-tail' and '[state] cannot save:' not in log:
            raise RuntimeError('Expected writer failure was not observed')
        results.append({'mode': mode, 'exit': expected, 'accepted': int(match[2]), 'rejected': int(match[3]),
                        'completed': int(match[4]), 'runtime_result': int(match[9]), 'passed': True})
    length_log = execute(bounded, [str(executable), 'section-limits', 'unused', *host_args],
                         directory, env, 'section-limits')
    if 'GS_SECTION_LIMIT_TEST checks=3 actual_runtime_result=0 passed=1' not in length_log:
        raise RuntimeError('Native bridge section-size controls failed: ' + length_log[-4000:])
    # Only freshly generated own-fixture state outputs are compacted here.
    retained = []
    for name in ('early.state', 'tail.state'):
        p = directory / name
        digest = sha(p)
        target = p.with_suffix('.state.gz')
        with p.open('rb') as inp, gzip.open(target, 'wb', compresslevel=6) as out:
            shutil.copyfileobj(inp, out)
        with gzip.open(target, 'rb') as inp:
            if hashlib.file_digest(inp, 'sha256').hexdigest() != digest:
                raise RuntimeError('Own API snapshot compression changed bytes')
        retained.append({'file': str(target), 'raw_SHA256': digest, 'encoded_SHA256': sha(target)})
        p.unlink()
    result = {'passed': True, 'scope': 'Own headless caller over original host/runtime; callback/queue shutdown only, not physical input/window/audio.',
              'cases': results, 'retained': retained, 'sentinel_preserved': True, 'GS_section_length_checks': 3,
              'race_accepted': sum(x['accepted'] for x in results if x['mode'] == 'closing-race'),
              'race_rejected': sum(x['rejected'] for x in results if x['mode'] == 'closing-race')}
    (directory / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    return result
