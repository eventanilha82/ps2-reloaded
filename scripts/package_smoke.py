#!/usr/bin/env python3
"""Build/extract a native framework candidate and exercise only its own CLI payload."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
from synthetic import make_iso
from package_common import digest
from package_framework import native_platform


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--supervisor', type=Path, help='Existing native Windows build-Job adapter')
    parser.add_argument('--work', type=Path, required=True, help='New owned log directory')
    args = parser.parse_args()
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE='1', PYTHONUTF8='1',
               REA_NO_FETCH='1', RUSTUP_AUTO_INSTALL='0')
    # A conflicting ambient target must not select a stale target/release executable.
    env['CARGO_BUILD_TARGET'] = 'unavailable-ambient-target-must-be-overridden'
    records = []

    def run(label, command, cwd, expected=0, seconds=60):
        if os.name == 'nt':
            if not args.supervisor:
                raise ValueError('Windows proof requires its native build-Job adapter')
            log = work / (label + '.log')
            # The adapter uses run_logged's existing suspended-create/Job ownership.
            # Killing this adapter also closes its non-inheritable Job handle.
            completed = subprocess.run([str(args.supervisor.resolve()), str(log), str(seconds),
                                        str(cwd), *command], env=env, cwd=cwd,
                                       capture_output=True, text=True, encoding='utf-8', timeout=seconds+20)
            output = log.read_text(encoding='utf-8') if log.exists() else ''
            if completed.returncode:
                raise RuntimeError(f'{label}: {completed.stderr[-2000:]} {output[-2000:]}')
            record = json.loads(completed.stdout)
            if record.get('root_reaped') is not True or record.get('tree_closed') is not True:
                raise RuntimeError('Windows build Job did not confirm complete cleanup')
        else:
            from ee_reference_smoke import bounded
            failure = None
            try:
                bounded(command, work, env, label, seconds, cwd=cwd)
            except RuntimeError as error:
                failure = error
            record = json.loads((work / (label + '-process.json')).read_text())
            if (record.get('reaped') is not True or record.get('group_absent') is not True or
                    record.get('forced_kill') is not False):
                raise RuntimeError('POSIX proof group did not close cleanly') from failure
            if failure and record.get('exit') != expected:
                raise failure
            output = (work / (label + '.stdout')).read_text(encoding='utf-8')
        records.append({'name': label, 'expected': expected, **record})
        (work / 'processes.json').write_text(json.dumps(records, indent=2) + '\n', encoding='utf-8')
        if record.get('exit') != expected:
            raise RuntimeError(f'{label}: expected exit {expected}, observed {record.get("exit")}: {output[-2000:]}')
        return output

    built = json.loads(run('build-candidate', [sys.executable, str(ROOT / 'scripts/package_framework.py')], ROOT,
                           seconds=900).splitlines()[-1])
    archive = ROOT / built['archive']
    if digest(archive) != built['sha256'] or built['platform'] != native_platform():
        raise RuntimeError('Native candidate archive/target identity differs')
    # Preserve the evidence and extracted bytes. The CI machine owns this temporary path.
    consumer = Path(tempfile.mkdtemp(prefix="ps2-reloaded consumer d'Ação "))
    if consumer.is_relative_to(ROOT):
        raise RuntimeError('Consumer must be outside the source checkout')
    if built['platform'] == 'macos-aarch64':
        run('extract-Mac-ZIP', ['/usr/bin/ditto', '-xk', str(archive), str(consumer)], ROOT)
    elif archive.suffix == '.zip':
        with zipfile.ZipFile(archive) as bundle:
            bundle.extractall(consumer)
    else:
        run('extract-Linux-TAR', ['tar', '-xzf', str(archive), '-C', str(consumer),
                                  '--no-same-owner'], ROOT)
    roots = list(consumer.iterdir())
    if len(roots) != 1 or not roots[0].is_dir():
        raise RuntimeError('Unexpected extracted package root')
    project = roots[0]
    verifier = [sys.executable, str(project / 'scripts/package_framework.py')]
    run('verify-extracted', [*verifier, '--verify', str(project)], consumer)
    meta = json.loads((project / 'package.json').read_text(encoding='utf-8'))
    member = meta.get('launcher', 'bin/ps2-reloaded')
    executable = project / member
    if digest(executable) != meta['files'][member]['sha256']:
        raise RuntimeError('Extracted native launcher differs')
    state = consumer / 'state-must-remain-absent'
    cli = [str(executable), '--project', str(project), '--state-dir', str(state)]
    version = run('actual-version', [*cli, '--version'], consumer)
    help_text = run('actual-help', [*cli, '--help'], consumer)
    if 'ps2-reloaded' not in version or 'build-gs' not in help_text:
        raise RuntimeError('The extracted native CLI did not report its public commands')
    if built['platform'] != 'windows-x86_64':
        wrapped = run('actual-shell-wrapper', [str(project / 'ps2-reloaded'), '--version'], consumer)
        if wrapped != version:
            raise RuntimeError('Shell wrapper differs from the extracted executable')
    doctor = run('actual-doctor-unprepared', [*cli, 'doctor'], consumer, expected=1)
    if 'Native runtime: missing, dirty or wrong revision' not in doctor or state.exists():
        raise RuntimeError('Unprepared extracted candidate hid its missing dependencies or wrote state')
    run('verify-after-CLI', [*verifier, '--verify', str(project)], consumer)
    card = project / '.work/own-card.ps2'
    card.parent.mkdir()
    card.write_bytes(b'Owned persistent marker; no commercial save')
    frozen_card = digest(card), card.stat().st_mtime_ns
    run('verify-installed', [*verifier, '--verify-installed', str(project)], consumer)
    run('unexpected-state-refused', [*verifier, '--verify', str(project)], consumer, expected=1)
    before = executable.read_bytes(), executable.stat()
    try:
        executable.write_bytes(before[0] + b'owned tamper control')
        run('tampered-payload-refused', [*verifier, '--verify-installed', str(project)], consumer, expected=1)
    finally:
        executable.write_bytes(before[0])
        executable.chmod(before[1].st_mode & 0o777)
        os.utime(executable, ns=(before[1].st_atime_ns, before[1].st_mtime_ns))
    run('verify-restored', [*verifier, '--verify-installed', str(project)], consumer)
    if frozen_card != (digest(card), card.stat().st_mtime_ns) or state.exists():
        raise RuntimeError('Integrity/CLI checks changed persistent input or created runtime state')
    # Use the existing public source preparation in the extracted installation.
    # No compiler, executable or source is copied/symlinked from the development checkout.
    run('prepare-pinned-sources', [sys.executable, str(project / 'scripts/fetch_upstreams.py'),
                                 '--sources-only'], consumer, seconds=300)
    prepared = run('actual-doctor-prepared', [*cli, 'doctor'], consumer)
    if 'Native generators: pending' not in prepared or state.exists():
        raise RuntimeError('Prepared source-only consumer has unexpected compiler/state data')
    iso = make_iso(consumer / "Jogos d'Ação" / 'Own.ISO')
    frozen_iso = digest(iso)
    inspected = json.loads(run('actual-inspect', [*cli, 'inspect', str(iso)], consumer))
    if inspected['revision_status'] != 'fingerprinted-unverified' or digest(iso) != frozen_iso:
        raise RuntimeError('Public inspection changed the owned ISO or overstated compatibility')
    run('verify-prepared-installed', [*verifier, '--verify-installed', str(project)], consumer)
    if frozen_card != (digest(card), card.stat().st_mtime_ns):
        raise RuntimeError('Public source preparation or inspection changed the owned card')
    if list((project / 'scripts').rglob('__pycache__')):
        raise RuntimeError('Extracted verifier mutated its inventory with bytecode')
    result = {'format': 1, 'passed': True, 'platform': built['platform'],
              'source_commit': built['source_commit'], 'source_worktree_dirty': built['source_worktree_dirty'],
              'archive_SHA256': built['sha256'], 'launcher_SHA256': digest(executable),
              'package_files': len(meta['files']), 'rust_notice_packages': len(meta['rust_notices']),
              'outside_checkout': True, 'Unicode_space_paths': True,
              'process_supervision': 'native-build-job' if os.name == 'nt' else 'bounded-posix-group',
              'owned_command_count': len(records), 'owned_trees_closed': True,
              'actual_extracted_version_help_inspect': True, 'ambient_Cargo_target_overridden': True,
              'unprepared_doctor_refuses_without_state': True,
              'public_pinned_sources_prepared_in_extracted_package': True,
              'prepared_doctor_pending_without_state': True,
              'installed_payload_preserves_card_SHA256_and_mtime': True,
              'tamper_and_unexpected_state_refused': True, 'restored_payload_verified': True,
              'binary_dependencies': meta.get('binary_dependencies'),
              'build_and_run_ISO_from_package_qualified': False,
              'clean_install_or_retail_or_physical_devices_qualified': False,
              'consumer_directory': str(consumer)}
    (work / 'result.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
