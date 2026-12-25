#!/usr/bin/env python3
"""Build/extract a native framework candidate and exercise only its own CLI payload."""
import argparse
from contextlib import ExitStack, chdir
import json
import os
import shlex
import shutil
from pathlib import Path
from subprocess import TimeoutExpired
import sys
import tempfile
import time
import tomllib

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
from synthetic import make_iso
from native_test_process import windows_job
from package_common import digest, package_member
from package_framework import native_platform
from package_incremental_smoke import consumer_command, verify_consumer_result
from package_recovery_smoke import check as check_recovery, check_upgrade, extract_candidate, read_archive_catalog

NATIVE_FAILURE_LOG_BYTES = 64 * 1024


def retain_native_reports(consumer, work, *, failed=False):
    reports = ('run-*/result.json', 'run-*/**/*-process.json',
               'run-*/cli-options/result.json', 'run-*/cli-options/*-cleanup.json',
               'Estado */result.json', 'Estado */native-result.json',
               'incremental/result.json', 'incremental/processes.json', 'incremental/interrupted-update.json',
               'mfifo/result.json', 'mfifo/*-process.json', 'mfifo/*-runtime.log')
    diagnostics = ('run-*/native-ISO-build.stderr', 'run-*/state/builds/native-*/build.log',
                   'run-*/state/builds/native-*/games/*/explore.log') if failed else ()
    for study in consumer.glob('*/.work/consumer-native-proof'):
        if study.resolve() != study:
            continue
        for pattern in (*reports, *diagnostics):
            for source in study.glob(pattern):
                if not source.is_file() or source.resolve() != source:
                    continue
                dest = work / 'native-reports' / source.relative_to(study)
                dest.parent.mkdir(parents=True, exist_ok=True)
                if pattern in diagnostics:
                    with source.open('rb') as log:
                        log.seek(max(0, source.stat().st_size - NATIVE_FAILURE_LOG_BYTES))
                        dest.write_bytes(log.read(NATIVE_FAILURE_LOG_BYTES))
                else:
                    shutil.copyfile(source, dest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--supervisor', type=Path, help='Existing native Windows build-Job adapter')
    parser.add_argument('--work', type=Path, required=True, help='New owned log directory')
    parser.add_argument('--retain', action='store_true', help='Retain the native archive and producer receipt under dist/ci; requires clean source')
    parser.add_argument('--keep-consumer', action='store_true',
                        help='Keep the temporary consumer installation for follow-up tests')
    parser.add_argument('--default-native-gs', action='store_true',
                        help='Produce a native-default candidate and test its ordinary CLI commands')
    source = parser.add_mutually_exclusive_group()
    source.add_argument('--source-archive', type=Path, help='Also prove native ISO/AOT consumption using this original pinned GS archive')
    source.add_argument('--gs-input-package', type=Path, help='Prove native Metal consumption using pinned inputs from an extracted package')
    source.add_argument('--upgrade', type=Path, nargs=2, metavar=('PREVIOUS', 'CANDIDATE'),
                        help='Prepare a disposable installation from a verified delivery pair and upgrade it to another')
    parser.add_argument('--dependency-archives', type=Path, help='Pinned Shaderc or Windows GS/SDL source archives for the producer')
    parser.add_argument('--windows-proof-driver', type=Path, help='Existing native Windows own-ISO CI driver')
    parser.add_argument('--vcvars', type=Path, help='Installed x64 vcvars64.bat for the Windows consumer proof')
    args = parser.parse_args()
    platform = native_platform()
    if args.gs_input_package and platform != 'macos-aarch64':
        parser.error('--gs-input-package requires native macOS ARM64')
    if args.default_native_gs and not (args.source_archive or args.gs_input_package):
        parser.error('--default-native-gs requires --source-archive or --gs-input-package')
    native = bool(args.source_archive or args.gs_input_package or args.upgrade)
    windows_inputs = (args.windows_proof_driver, args.vcvars)
    if any(windows_inputs) and (not native or platform != 'windows-x86_64'):
        parser.error('Windows proof inputs require --source-archive or --upgrade on native Windows x86_64')
    if args.dependency_archives and (not args.source_archive or platform == 'macos-aarch64'):
        parser.error('--dependency-archives requires --source-archive on Linux or Windows')
    if args.source_archive and platform != 'macos-aarch64' and not args.dependency_archives:
        parser.error('Native Linux and Windows consumers require --dependency-archives')
    if native and platform == 'windows-x86_64' and not all((*windows_inputs, args.supervisor)):
        parser.error('Windows native consumer requires the original CI driver, x64 vcvars and Job supervisor')
    work = args.work.resolve()
    upgrade = None
    temporary = None
    if args.upgrade:
        from package_candidate import verify

        if args.retain:
            parser.error('--upgrade consumes retained delivery pairs and does not produce a candidate')
        directories = [path.resolve(strict=True) for path in args.upgrade]
        temporary = Path(tempfile.gettempdir()).resolve()
        for location, label in ((work, '--work'), (temporary, 'Temporary directory')):
            if any(ancestor.is_dir() and any(ancestor.samefile(directory) for directory in directories)
                   for ancestor in (location, *location.parents)):
                parser.error(f'{label} must be outside both candidate directories')
        receipts = [verify(directory) for directory in directories]
        if any(receipt['platform'] != platform for receipt in receipts):
            parser.error('--upgrade requires two delivery pairs for this host')
        if receipts[0]['source_commit'] == receipts[1]['source_commit']:
            parser.error('--upgrade requires different source revisions')
        upgrade = [(directory / receipt['candidate']['file'], receipt)
                   for directory, receipt in zip(directories, receipts, strict=True)]
        root_name = 'ps2-reloaded-macos-arm64' if platform == 'macos-aarch64' else 'ps2-reloaded-' + platform
        for archive, receipt in upgrade:
            catalog = read_archive_catalog(archive, root_name, platform)
            if (not catalog.get('native_gs') or catalog.get('platform') != platform or
                    catalog.get('source_commit') != receipt['source_commit'] or
                    catalog.get('source_worktree_dirty') is not False):
                parser.error('--upgrade requires native GS payloads matching both producer receipts')
    work.mkdir(parents=True, exist_ok=False)
    prefix = "ps2-reloaded consumer d'Ação "
    with ExitStack() as scratch:
        if args.keep_consumer:
            consumer = Path(tempfile.mkdtemp(prefix=prefix, dir=temporary)).resolve()
            print(f'Retaining consumer installation at {consumer}', file=sys.stderr)
        else:
            consumer = Path(scratch.enter_context(tempfile.TemporaryDirectory(prefix=prefix, dir=temporary))).resolve()
        if platform == 'macos-aarch64':
            # Use the spelling returned by the volume for the Unicode path.
            # pathlib can retain the caller's spelling while the Rust CLI uses realpath.
            with chdir(consumer):
                consumer = Path.cwd()
        if any(ancestor.samefile(ROOT) for ancestor in (consumer, *consumer.parents)):
            raise RuntimeError('Consumer must be outside the source checkout')
        try:
            built, result = exercise(args, work, consumer, platform, native, upgrade)
        except BaseException as failure:
            try:
                retain_native_reports(consumer, work, failed=True)
            except Exception as error:
                failure.add_note(f'Unable to retain native test reports: {error}')
            raise
        else:
            retain_native_reports(consumer, work)
    if args.retain:
        from package_candidate import retain
        if (os.environ.get('GITHUB_ACTIONS') == 'true' and
                built['source_commit'] != os.environ.get('GITHUB_SHA')):
            raise RuntimeError('Candidate source differs from the assigned CI revision')
        retained = retain(ROOT, built, result)
        if output := os.environ.get('GITHUB_OUTPUT'):
            with open(output, 'a', encoding='utf-8') as stream:
                stream.write('candidate_directory=' + retained['directory'] + '\n')
        result['retained_candidate'] = retained
    (work / 'result.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result))


def exercise(args, work, consumer, platform, native, upgrade):
    mac_gs = platform == 'macos-aarch64' and native
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE='1', PYTHONUTF8='1',
               REA_NO_FETCH='1', RUSTUP_AUTO_INSTALL='0')
    # A conflicting ambient target must not select a stale target/release executable.
    env['CARGO_BUILD_TARGET'] = 'unavailable-ambient-target-must-be-overridden'
    records = []

    def run(label, command, cwd, expected=0, seconds=60):
        started = time.monotonic()
        print(f'PACKAGE_PHASE start {label} limit={seconds}s', file=sys.stderr, flush=True)
        record = {}
        try:
            if os.name == 'nt':
                if not args.supervisor:
                    raise ValueError('Windows proof requires its native build-Job adapter')
                record, output = windows_job(args.supervisor.resolve(), label, command, cwd, work, env, seconds)
            else:
                from ee_reference_smoke import bounded
                failure = None
                report = work / (label + '-process.json')
                try:
                    bounded(command, work, env, label, seconds, cwd=cwd)
                except TimeoutExpired:
                    record = json.loads(report.read_text())
                    raise
                except RuntimeError as error:
                    failure = error
                record = json.loads(report.read_text())
                if (record.get('reaped') is not True or record.get('group_absent') is not True or
                        record.get('forced_kill') is not False):
                    raise RuntimeError('POSIX proof group did not close cleanly') from failure
                if failure and record.get('exit') != expected:
                    raise failure
                output = (work / (label + '.stdout')).read_text(encoding='utf-8')
        finally:
            elapsed = time.monotonic() - started
            status = record.get('exit', 'unavailable')
            print(f'PACKAGE_PHASE end {label} elapsed={elapsed:.2f}s exit={status}',
                  file=sys.stderr, flush=True)
        records.append({'name': label, 'expected': expected, **record})
        (work / 'processes.json').write_text(json.dumps(records, indent=2) + '\n', encoding='utf-8')
        if record.get('exit') != expected:
            raise RuntimeError(f'{label}: expected exit {expected}, observed {record.get("exit")}: {output[-2000:]}')
        return output

    if upgrade:
        archive, predecessor = upgrade[0]
        built = {'platform': predecessor['platform'], 'source_commit': predecessor['source_commit'],
                 'source_worktree_dirty': predecessor['qualification']['source_worktree_dirty'],
                 'sha256': predecessor['candidate']['SHA256'], 'native_gs_inputs': True}
    else:
        builder = [sys.executable, str(ROOT / 'scripts/package_framework.py')]
        if mac_gs:
            builder = [sys.executable, str(ROOT / 'scripts/package_macos.py')]
            if args.gs_input_package:
                builder.extend(['--gs-input-package', str(args.gs_input_package.absolute())])
            else:
                builder.extend(['--gs-source-archive', str(args.source_archive.absolute())])
        elif args.source_archive:
            builder.extend(['--gs-source-archive', str(args.source_archive.absolute()),
                            '--dependency-archives', str(args.dependency_archives.absolute())])
        if args.default_native_gs:
            builder.append('--default-native-gs')
        built = json.loads(run('build-candidate', builder, ROOT, seconds=900).splitlines()[-1])
        archive = ROOT / built['archive']
    if digest(archive) != built['sha256'] or built['platform'] != native_platform():
        raise RuntimeError('Native candidate archive/target identity differs')
    extract_candidate(archive, consumer, platform, run, 'extract-candidate')
    roots = list(consumer.iterdir())
    if len(roots) != 1 or not roots[0].is_dir():
        raise RuntimeError('Unexpected extracted package root')
    project = roots[0]
    verifier = [sys.executable, str(project / 'scripts/package_framework.py')]
    run('verify-extracted', [*verifier, '--verify', str(project)], consumer)
    meta = json.loads((project / 'package.json').read_text(encoding='utf-8'))
    if (meta.get('source_commit') != built['source_commit'] or
            meta.get('source_worktree_dirty') is not built['source_worktree_dirty']):
        raise RuntimeError('Extracted inventory and producer source identity differ')
    if mac_gs and (built.get('native_gs_inputs') is not True or
                   meta.get('native_gs', {}).get('backend') != 'metal'):
        raise RuntimeError('The macOS consumer must receive the Metal package')
    if native and (built.get('native_gs_inputs') is not True or not meta.get('native_gs')):
        raise RuntimeError('The native consumer must receive its GS input archives in the package')
    package_default = meta.get('native_gs', {}).get('default_backend_changed', False)
    if not upgrade and package_default is not args.default_native_gs:
        raise RuntimeError('Extracted GS default differs from the requested candidate profile')
    member = meta.get('launcher', 'bin/ps2-reloaded')
    executable = project / member
    launcher_sha = digest(executable)
    if launcher_sha != meta['files'][member]['sha256']:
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
    native_proof = recovery = incremental = None
    profiles = []
    if native and platform == 'windows-x86_64':
        from windows_package_consumer import check as check_windows_consumer
        native_proof, profiles, incremental = check_windows_consumer(project, executable, meta['native_gs'], args, env, run)
    elif native:
        # Use only native development tools and fresh package-owned inputs.
        # No source checkout tools, compiled prefix, AOT cache or Rust compiler is borrowed.
        native_home, native_tmp = consumer / 'native-home', consumer / 'native-tmp'
        native_home.mkdir()
        native_tmp.mkdir()
        env = dict(PATH='/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin',
                   HOME=str(native_home), TMPDIR=str(native_tmp), LANG='C.UTF-8',
                   PYTHONDONTWRITEBYTECODE='1', PYTHONUTF8='1', REA_NO_FETCH='1',
                   CARGO_NET_OFFLINE='true', RUSTUP_AUTO_INSTALL='0',
                   CARGO_HOME=str(consumer / 'unused-cargo'), CARGO_TARGET_DIR=str(consumer / 'unused-target'))
        pin = next(pin for pin in tomllib.loads((project / 'third_party/pins.toml').read_text())['reference']
                   if pin['name'] == 'pcsx2-gs-metal-proof')
        if mac_gs:
            # Bootstrap invokes python3 by name. Keep the caller's interpreter
            # without exposing the rest of the producer's tool directory.
            host_bin = consumer / 'host-bin'
            host_bin.mkdir()
            python = host_bin / 'python3'
            python.write_text('#!/bin/sh\nexec ' + shlex.quote(sys.executable) + ' "$@"\n', encoding='utf-8')
            python.chmod(0o755)
            env['PATH'] = str(host_bin) + os.pathsep + env['PATH']
        consumer_archive = package_member(project, meta['native_gs']['source_archive'])
        if digest(consumer_archive) != pin['source_sha256']:
            raise RuntimeError('Extracted consumer GS archive differs from its source pin')
        archive_frozen = digest(consumer_archive), consumer_archive.stat().st_mtime_ns
        # The public bootstrap fetches pinned open sources; runtime builds stay offline.
        env['REA_NO_FETCH'] = '0'
        try:
            run('public-consumer-dependencies', ['bash', str(project / 'scripts/bootstrap.sh'),
                                               '--dependencies-only'], project, seconds=600)
        finally:
            env['REA_NO_FETCH'] = '1'
        if mac_gs:
            env['PATH'] = str(project / '.tools/python/bin') + os.pathsep + env['PATH']
        window_flags = [] if mac_gs else ['--virtual-window']
        output = run('actual-consumer-native-ISO',
                     [sys.executable, str(project / 'scripts/gs_iso_smoke.py'),
                      '--consumer-project', str(project), '--source-archive', str(consumer_archive),
                      '--cli', str(executable), '--work', str(project / '.work/consumer-native-proof'),
                      '--cli-options', *window_flags], project, seconds=1200)
        decoder = json.JSONDecoder()
        candidates, offset = [], 0
        while (begin := output.find('{', offset)) >= 0:
            try:
                value, end = decoder.raw_decode(output, begin)
            except json.JSONDecodeError:
                offset = begin + 1
                continue
            if isinstance(value, dict) and value.get('actual_ISO_to_Rust_to_AOT_to_native_GS'):
                candidates.append(value)
            offset = end
        if len(candidates) != 1:
            raise RuntimeError('Expected exactly one actual extracted native ISO proof')
        native_proof = candidates[0]
        report_path = Path(native_proof['result'])
        expected_generators = 'bootstrap' if mac_gs else 'pending'
        expected_os, expected_arch = ('darwin', 'arm64') if mac_gs else ('linux', 'x86_64')
        expected_backend = 'metal' if mac_gs else 'vulkan'
        if (not report_path.resolve().is_relative_to(project / '.work/consumer-native-proof') or
                json.loads(report_path.read_text()) != {k: v for k, v in native_proof.items() if k != 'result'} or
                native_proof.get('passed') is not True or
                native_proof.get('extracted_consumer_without_checkout_links') is not True or
                native_proof.get('backend') != expected_backend or
                native_proof['doctor']['before_build_state'] != expected_generators or
                native_proof['doctor']['CLI_SHA256'] != digest(executable)):
            raise RuntimeError('Extracted native proof identity, source or compiler independence differs')
        option_effects = native_proof.get('extracted_CLI_option_effects')
        options_report = report_path.parent / 'cli-options/result.json'
        if (not isinstance(option_effects, dict) or option_effects.get('passed') is not True or
                option_effects.get('CLI_SHA256') != digest(executable) or option_effects.get('host_os') != expected_os or
                option_effects.get('host_arch') != expected_arch or
                option_effects.get('script_SHA256') != digest(project / 'scripts/cli_options_smoke.py') or
                option_effects.get('result_SHA256') != digest(options_report)):
            raise RuntimeError('Extracted CLI option proof differs from the package or report')
        owned_processes = [json.loads(path.read_text()) for path in report_path.parent.rglob('*-process.json')]
        if not owned_processes or any(p.get('reaped') is not True or p.get('group_absent') is not True or
                                      p.get('forced_kill') is not False for p in owned_processes):
            raise RuntimeError('Extracted native proof left a process tree or required a forced kill')
        if (archive_frozen != (digest(consumer_archive), consumer_archive.stat().st_mtime_ns) or
                (consumer / 'unused-cargo').exists() or (consumer / 'unused-target').exists()):
            raise RuntimeError('Consumer changed the original archive or invoked a Rust build')
        cached = native_proof['cached_native_inputs']
        profiles = [(cached['receipt']['path'], [item['path'] for item in cached.values()])]
        if platform == 'linux-x86_64':
            icd = native_proof['software_vulkan_icd']
            if not Path(icd).is_file():
                raise RuntimeError('Recovery lost the original software Vulkan ICD')
            env['VK_ICD_FILENAMES'] = icd
        study = project / '.work/consumer-native-proof'
        incremental_work = study / 'incremental'
        # A retained predecessor's script may accept only explicit mixer names.
        # Test omission when qualifying a newly produced Linux package.
        incremental_spu2 = None if package_default or (platform == 'linux-x86_64' and not upgrade) else 'pcsx2'
        run('consumer-native-incremental',
            consumer_command(project, executable, consumer_archive, incremental_work,
                             spu2_option=incremental_spu2, package_default=package_default),
            project, seconds=1200)
        incremental = verify_consumer_result(project, executable, consumer_archive, incremental_work, expected_backend,
                                             spu2_option=incremental_spu2, package_default=package_default)
        native_proof = {'report': native_proof, 'report_SHA256': digest(report_path),
                        'retained_report': (Path('native-reports') / report_path.relative_to(study)).as_posix(),
                        'retained_options_report': (Path('native-reports') /
                                                    options_report.relative_to(study)).as_posix(),
                        'owned_process_trees_closed': len(owned_processes),
                        'public_dependencies_only_bootstrap': True,
                        'native_GS_source_from_package': True,
                        'fresh_native_compilers_and_AOT': True, 'Rust_build_not_used': True,
                        'original_GS_archive_SHA256_and_mtime_preserved': True}
    run('verify-prepared-installed', [*verifier, '--verify-installed', str(project)], consumer)
    if native_proof:
        env.update(SDL_AUDIODRIVER='dummy', PS2_VU_JIT='0')
        recovery = check_recovery(archive, built['sha256'], project, meta, profiles, card, work, run,
                                  owned_root=consumer)
    if upgrade:
        incoming, replacement = upgrade[1]
        migration = check_upgrade(incoming, replacement['candidate']['SHA256'], project, meta,
                                  replacement['source_commit'], profiles, card, work, run,
                                  owned_root=consumer)
        if digest(archive) != built['sha256']:
            raise RuntimeError('Verified predecessor archive changed')
    if frozen_card != (digest(card), card.stat().st_mtime_ns):
        raise RuntimeError('Public source preparation or inspection changed the owned card')
    if list((project / 'scripts').rglob('__pycache__')):
        raise RuntimeError('Extracted verifier mutated its inventory with bytecode')
    result = {'format': 1, 'passed': True, 'platform': built['platform'],
              'source_commit': built['source_commit'], 'source_worktree_dirty': built['source_worktree_dirty'],
              'archive_SHA256': built['sha256'], 'launcher_SHA256': launcher_sha,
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
              'build_and_run_ISO_from_package_qualified': native_proof is not None,
              'native_GS_inputs_from_package': bool(native_proof and meta.get('native_gs')),
              'native_GS_default_profile': package_default,
              'native_ISO_consumer': native_proof,
              'native_incremental': incremental,
              'native_installation_recovery': recovery,
              'clean_install_or_retail_or_physical_devices_qualified': False,
              'consumer_directory': str(consumer) if args.keep_consumer else None}
    if upgrade:
        result['native_cross_revision_upgrade'] = {
            **migration, 'from_archive_SHA256': built['sha256'],
            'to_archive_SHA256': replacement['candidate']['SHA256']}
    return built, result


if __name__ == '__main__':
    main()
