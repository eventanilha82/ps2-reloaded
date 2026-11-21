#!/usr/bin/env python3
"""Build and execute the original Vulkan GS component; no PS2 game or CPU."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import signal
import sys
import time

from ee_reference_smoke import bounded
from gs_smoke import interrupted

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-archive', type=Path, required=True)
    parser.add_argument('--icd', type=Path, help='Vulkan ICD; defaults explicitly to Mesa Lavapipe')
    args = parser.parse_args()
    signal.signal(signal.SIGTERM, interrupted)
    if sys.platform != 'linux' or platform.machine() not in ('x86_64', 'aarch64'):
        parser.error('Requires an actual Linux x86_64 or ARM64 execution environment')
    icds = [args.icd] if args.icd else sorted(Path('/usr/share/vulkan/icd.d').glob('lvp_icd.*.json'))
    if len(icds) != 1:
        parser.error('Provide one ICD explicitly; no automatic GPU fallback is used')
    icd = icds[0].resolve(strict=True)
    work = ROOT / '.work/gs-vulkan-smoke' / str(time.time_ns())
    work.mkdir(parents=True)
    environment = {k: v for k, v in os.environ.items() if not k.startswith(('PS2_', 'VK_', 'MESA_', 'LD_'))}
    bounded([str(ROOT / 'scripts/cargo.sh'), 'build', '--release', '--locked', '-p', 'ps2-reloaded',
             '--example', 'build_gs_native'], work, environment, 'launcher-build', 600)
    example = ROOT / 'target/release/examples/build_gs_native'
    try:
        build = json.loads(bounded([str(example), str(ROOT), str(args.source_archive.resolve(strict=True))],
                                   work, environment, 'component-build', 900))
    except BaseException:
        # Keep the failure and expose only this component's logs. In CI the
        # temporary runner disappears, so a path alone cannot diagnose a build.
        error_file = work / 'component-build.stderr'
        error = error_file.read_text(errors='replace') if error_file.is_file() else ''
        print(error[-5000:], file=sys.stderr)
        component_root = (ROOT / '.work/gs-wgpu/component').resolve()
        for line in error.splitlines():
            if '; see ' not in line:
                continue
            log = Path(line.rsplit('; see ', 1)[1].strip())
            if log.name == 'build.log' and log.is_file() and not log.is_symlink() and log.resolve().is_relative_to(component_root):
                selected = []
                before = []
                following = 0
                with log.open(errors='replace') as source:
                    for entry in source:
                        if any(marker in entry for marker in ('error:', 'CMake Error', 'undefined reference', 'FAILED:')):
                            selected.extend(before + [entry])
                            following = 3
                        elif following:
                            selected.append(entry)
                            following -= 1
                        before = (before + [entry])[-2:]
                        if sum(map(len, selected)) >= 14000:
                            break
                print(''.join(selected)[:14000], file=sys.stderr)
                with log.open('rb') as source:
                    source.seek(max(0, log.stat().st_size - 6000))
                    print(source.read().decode(errors='replace'), file=sys.stderr)
        raise
    if build['backend'] != 'vulkan':
        raise RuntimeError('Rust did not select native Vulkan')
    checks = Path(build['checks'])
    compiler = Path(build['directory']) / 'build/libshaderc_shared.so.1'
    bounded([sys.executable, str(ROOT / 'tests/shaderc_probe.py'), str(compiler)],
            work, environment, 'compiler-CAPI', 30, cwd=work)
    runtime_directory = work / 'xdg'
    runtime_directory.mkdir(mode=0o700)
    environment.update(VK_ICD_FILENAMES=str(icd), XDG_RUNTIME_DIR=str(runtime_directory))
    output = bounded([str(checks), build['resources']], work, environment, 'Vulkan-GS', 120, cwd=work)
    if 'failures=0 backend=GSDeviceVK original_GS=1 guest_CPU=none' not in output:
        raise RuntimeError('Missing explicit native Vulkan component completion')
    processes = []
    for path in sorted(work.glob('*-process.json')):
        record = json.loads(path.read_text())
        try:
            os.killpg(record['pid'], 0)
        except ProcessLookupError:
            record['group_absent'] = True
        else:
            raise RuntimeError('A component test process group remains active')
        processes.append(record)
    report = {'scope': 'Original GSDeviceVK component with own GIF/snapshot/plane tests. No guest CPU, game, window, audio or FPS qualification.',
              'host_os': sys.platform, 'host_arch': platform.machine(), 'ICD': str(icd),
              'ICD_SHA256': sha(icd), 'ICD_descriptor': json.loads(icd.read_text()),
              'software_ICD_requested': args.icd is None, 'component': build,
              'checks_SHA256': sha(checks), 'compiler_SHA256': sha(compiler),
              'processes': processes, 'original_GS_output': output, 'goal_complete': False}
    (work / 'result.json').write_text(json.dumps(report, indent=2) + '\n')
    print(output, end='')
    print(json.dumps({'result': str(work / 'result.json'), 'scope': report['scope']}, indent=2))


if __name__ == '__main__':
    main()
