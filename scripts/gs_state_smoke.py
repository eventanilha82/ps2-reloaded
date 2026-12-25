#!/usr/bin/env python3
"""Own native-GS large state and fresh-process continuation checks."""
import filecmp
import gzip
import hashlib
import json
from pathlib import Path
import shutil


def sha(path):
    with Path(path).open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def check(executable, resources, directory, env, bounded, expected_sha256, *, alpha_test_fail=False):
    directory.mkdir()
    if sha(executable) != expected_sha256:
        raise RuntimeError('Native GS state-check executable changed')
    output = bounded([str(executable), str(resources), 'alignment'],
                     directory, env, 'alignment', 120, cwd=directory)
    alignment = [json.loads(line.removeprefix('NATIVE_TRANSFER_CHECK '))
                 for line in output.splitlines() if line.startswith('NATIVE_TRANSFER_CHECK ')]
    if (len(alignment) != 1 or alignment[0].get('passed') is not True
            or alignment[0].get('cases') != 96 or alignment[0].get('paths') != 3
            or alignment[0].get('offsets') != 16 or alignment[0].get('split') is not True
            or 'EXPLICIT_STOP: native GS transfer fixture completed; no guest CPU started' not in output):
        raise RuntimeError('Missing native GS input-alignment result')
    output = bounded([str(executable), str(resources), 'destination-alpha'],
                     directory, env, 'destination-alpha', 120, cwd=directory)
    destination_alpha = [json.loads(line.removeprefix('NATIVE_DESTINATION_ALPHA_CHECK '))
                         for line in output.splitlines() if line.startswith('NATIVE_DESTINATION_ALPHA_CHECK ')]
    if len(destination_alpha) != 1:
        raise RuntimeError('Missing native GS destination-alpha result')
    alpha = destination_alpha[0]
    expected_cases = {'metal': 24, 'vulkan': 48}.get(alpha.get('backend'))
    if (alpha.get('passed') is not True or expected_cases is None
            or alpha.get('cases') != expected_cases or alpha.get('pixels_per_case') != 4096
            or not isinstance(alpha.get('fetch_enabled_cases'), int)
            or not isinstance(alpha.get('fetch_disabled_cases'), int)
            or alpha['fetch_enabled_cases'] < 0 or alpha['fetch_disabled_cases'] < 0
            or alpha['fetch_enabled_cases'] + alpha['fetch_disabled_cases'] != expected_cases
            or 'EXPLICIT_STOP: native GS destination alpha fixture completed; no guest CPU started' not in output):
        raise RuntimeError('Invalid native GS destination-alpha result')
    report = {'alignment': alignment[0], 'destination_alpha': alpha}
    if alpha_test_fail:
        output = bounded([str(executable), str(resources), 'alpha-test-fail'],
                         directory, env, 'alpha-test-fail', 120, cwd=directory)
        marker = 'NATIVE_ALPHA_TEST_FAIL_CHECK '
        rows = [json.loads(line.removeprefix(marker))
                for line in output.splitlines() if line.startswith(marker)]
        expected = {'passed': True, 'backend': 'metal', 'cases': 24, 'words_per_plane': 4096}
        if (rows != [expected] or
                'EXPLICIT_STOP: native GS alpha-test fail fixture completed; no guest CPU started' not in output):
            raise RuntimeError('Missing native Metal alpha-test fail result')
        report['alpha_test_fail'] = rows[0]
    cases = []
    for scale in (1, 4):
        state = directory / f'scale-{scale}.state'
        reports = []
        for mode in ('write', 'read'):
            name = f'{mode}-{scale}'
            output = bounded([str(executable), str(resources), mode, str(scale), str(state)],
                             directory, env, name, 120, cwd=directory)
            rows = [json.loads(line.removeprefix('NATIVE_STATE_CHECK '))
                    for line in output.splitlines() if line.startswith('NATIVE_STATE_CHECK ')]
            if len(rows) != 1 or rows[0]['passed'] is not True or rows[0]['mode'] != mode or rows[0]['scale'] != scale:
                raise RuntimeError('Missing native GS state result: ' + name)
            if 'EXPLICIT_STOP: native GS state fixture completed; no guest CPU started' not in output:
                raise RuntimeError('Missing actual native state-check completion: ' + name)
            reports.append(rows[0])
        a, b = reports
        if a['target_hash'] != b['target_hash'] or a['after_hash'] != b['after_hash'] or b['fresh_process'] is not True:
            raise RuntimeError('Native target metadata/pixels or continuation differ across processes')
        first = Path(str(state) + '.write.after')
        second = Path(str(state) + '.read.after')
        if not filecmp.cmp(first, second, shallow=False):
            raise RuntimeError('Whole native GS continuation envelopes differ')
        if (scale == 4) != (state.stat().st_size > 18 * 1024 * 1024):
            raise RuntimeError('Native state fixture did not exercise the encoded-size boundary')
        files = {}
        for path in (state, first, second):
            digest = sha(path)
            encoded = path.with_suffix(path.suffix + '.gz')
            with path.open('rb') as source, gzip.open(encoded, 'wb', compresslevel=1) as target:
                shutil.copyfileobj(source, target)
            with gzip.open(encoded, 'rb') as source:
                if hashlib.file_digest(source, 'sha256').hexdigest() != digest:
                    raise RuntimeError('Own GS state compression changed bytes')
            files[path.name] = {'raw_bytes': path.stat().st_size, 'raw_SHA256': digest,
                                'file': str(encoded), 'encoded_SHA256': sha(encoded)}
            path.unlink()  # This invocation's own outputs only.
        cases.append({'scale': scale, 'write': a, 'read': b, 'whole_continuation_equal': True, 'retained': files})
    result = {'passed': True, 'scope': 'Own headless original-GS native component, encoded state size, physical targets and fresh-process continuation; no guest, physical AV or FPS acceptance.',
              **report, 'cases': cases, 'executable_SHA256': expected_sha256, 'goal_complete': False}
    (directory / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    return result
