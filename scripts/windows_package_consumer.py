"""Owned native Windows consumer proof using the existing public CLI and CI driver."""
import json
import os
from pathlib import Path
import re
import sys
import tomllib

from package_common import digest, package_member
from package_incremental_smoke import consumer_command, verify_consumer_result


def diagnostics(project, study):
    """Retain bounded errors/tails of this consumer's own native logs on failure."""
    for root in (project / '.work/win-aot', project / '.work/gs-wgpu', project / '.work/gs', study):
        for path in sorted(root.rglob('*.log')):
            if not path.is_file() or not path.stat().st_size:
                continue
            print('WINDOWS_CONSUMER_DIAGNOSTIC ' + str(path), file=sys.stderr)
            matches = 0
            with path.open(encoding='utf-8', errors='replace') as source:
                for line in source:
                    if re.search(r'\berror\b|FAILED:|Traceback|HOST_ERROR:|UNSUPPORTED_HOST_CALL:', line, re.I):
                        print(line[:2000], end='', file=sys.stderr)
                        matches += 1
                        if matches == 16:
                            break
            with path.open('rb') as source:
                source.seek(max(0, path.stat().st_size - 8192))
                print(source.read().decode('utf-8', errors='replace'), file=sys.stderr)


def check(project, executable, native_gs, args, env, run):
    if os.name != 'nt':
        raise ValueError('The Windows consumer proof requires its native host')
    project, executable = project.resolve(), executable.resolve()
    for name in ('.work/native-tools', '.work/gs-wgpu', '.work/gs', '.work/win-aot', '.tools/native'):
        if (project / name).exists():
            raise RuntimeError('Fresh consumer already contains compiled dependency/cache data: ' + name)
    if executable.resolve() != project / 'bin/ps2-reloaded.exe':
        raise RuntimeError('Windows consumer must use the extracted native launcher')
    instruments = {'driver': args.windows_proof_driver.resolve(), 'supervisor': args.supervisor.resolve(),
                   'vcvars': args.vcvars.resolve()}
    if any(not path.is_file() for path in instruments.values()):
        raise RuntimeError('Missing original CI driver/supervisor or installed x64 vcvars')
    instruments_frozen = {name: (digest(path), path.stat().st_mtime_ns) for name, path in instruments.items()}
    # Keep the installed Windows tool profile; remove development-checkout paths.
    checkout = Path(__file__).resolve().parents[1]
    path_parts = []
    for part in env.get('PATH', '').split(os.pathsep):
        candidate = Path(part.strip('"'))
        if not part or not candidate.is_absolute():
            continue
        try:
            resolved = candidate.resolve(strict=True)
        except (OSError, RuntimeError):
            continue
        if resolved.is_dir() and not resolved.is_relative_to(checkout):
            path_parts.append(part)
    for key in list(env):
        if key.startswith(('PS2_', 'SDL_', 'CARGO_', 'GIT_CONFIG_')) or key in (
                'CMAKE_PREFIX_PATH', 'CMAKE_TOOLCHAIN_FILE', 'PKG_CONFIG_PATH',
                'PKG_CONFIG_LIBDIR', 'LIBRARY_PATH', 'CPATH', 'CPLUS_INCLUDE_PATH', 'C_INCLUDE_PATH'):
            env.pop(key)
    consumer = project.parent
    scratch = consumer / 'native-tmp'
    scratch.mkdir()
    env.update(PATH=os.pathsep.join(path_parts), TEMP=str(scratch), TMP=str(scratch),
               CARGO_HOME=str(consumer / 'unused-cargo'), CARGO_TARGET_DIR=str(consumer / 'unused-target'),
               CARGO_NET_OFFLINE='true', RUSTUP_AUTO_INSTALL='0', REA_NO_FETCH='1',
               PYTHONDONTWRITEBYTECODE='1', PYTHONUTF8='1', PS2_GS_ADAPTER='warp')
    source_archive = package_member(project, native_gs['source_archive'])
    dependency_archives = package_member(project, native_gs['dependency_archives'], directory=True)
    frozen = {}
    for name, checksum in native_gs['files'].items():
        archive = package_member(project, name)
        if digest(archive) != checksum:
            raise RuntimeError('Extracted Windows source archive differs from its pin: ' + name)
        frozen[name] = {'SHA256': checksum, 'bytes': archive.stat().st_size, 'mtime_ns': archive.stat().st_mtime_ns}
    manifests = {path: (digest(path), path.stat().st_mtime_ns) for path in (project / 'games').glob('*.toml')}
    for path in manifests:
        profile = tomllib.loads(path.read_text(encoding='utf-8'))
        if 'SMOK_000.00' in profile['source'].get('boot_ids', []):
            raise RuntimeError('Owned ISO already matches a packaged title profile')
    diagnostic_state = consumer / 'native-doctor-state-must-remain-absent'
    cli = [str(executable), '--project', str(project), '--state-dir', str(diagnostic_state)]
    env['REA_NO_FETCH'] = '0'
    try:
        run('public-consumer-runtime-sources', [*cli, 'prepare-runtime-sources'], project, seconds=180)
    finally:
        env['REA_NO_FETCH'] = '1'
    if diagnostic_state.exists():
        raise RuntimeError('Public runtime source preparation created diagnostic state')
    checker = project / 'scripts/windows_host_smoke.py'
    study = project / '.work/consumer-native-proof'
    inputs = json.loads(run('consumer-owned-ISO-prepare', [sys.executable, str(checker), 'prepare', str(study)], project))

    def run_with_vcvars(label, command, *, trace=False):
        arguments = {f'PS2_RELOADED_PROOF_ARG_{index}': str(value) for index, value in enumerate(command)}
        invocation = ' '.join(f'"%{key}%"' for key in arguments)
        batch = study / (label + '.cmd')
        batch.write_bytes(('''@echo off
call "%PS2_RELOADED_PROOF_VCVARS%" >nul
if errorlevel 1 exit /b 1
''' + invocation + '\nexit /b %errorlevel%\n').replace('\n', '\r\n').encode('ascii'))
        phase = {**arguments, 'PS2_RELOADED_PROOF_VCVARS': str(instruments['vcvars'])}
        if trace:
            phase['PS2_RELOADED_NATIVE_TRACE'] = '1'
        env.update(phase)
        try:
            run(label, [env['COMSPEC'], '/d', '/c', batch.name], study, seconds=1200)
        except BaseException:
            diagnostics(project, study)
            raise
        finally:
            for key in phase:
                env.pop(key, None)

    reports, native_reports, profiles = [], [], []
    for mode in ('web-recomp', 'pcsx2'):
        state = study / ("Estado d'Ação " + mode)
        run_with_vcvars('actual-consumer-native-ISO-' + mode,
                        [instruments['driver'], project, source_archive, dependency_archives,
                         inputs['ISO'], inputs['control_ISO'], state, executable, mode], trace=True)
        try:
            report = json.loads(run('consumer-native-verify-' + mode,
                                   [sys.executable, str(checker), 'verify', str(study), '--spu2', mode], project, seconds=180))
        except BaseException:
            diagnostics(project, study)
            raise
        report_file = state / 'result.json'
        native_file = state / 'native-result.json'
        if (report != json.loads(report_file.read_text(encoding='utf-8')) or report.get('passed') is not True or
                report['SPU2'] != mode or report['public_CLI_SHA256'] != digest(executable)):
            raise RuntimeError('Actual Windows consumer report/CLI identity differs')
        native = json.loads(native_file.read_text(encoding='utf-8'))
        if Path(native['public_CLI']).resolve() != executable.resolve():
            raise RuntimeError('Windows driver substituted a source-checkout launcher')
        own_spu2_option = None if mode == 'web-recomp' else mode
        if (native['own_build_spu2_option'] != own_spu2_option or
                native['control_build_spu2_option'] != mode):
            raise RuntimeError('Windows consumer did not exercise the requested SPU2 option and control')
        for path in native['frozen_cache']:
            if not Path(path).resolve().is_relative_to(project):
                raise RuntimeError('Windows proof borrowed an AOT/artifact outside its extracted package')
        native_reports.append({'mode': mode, 'own_build_spu2_option': own_spu2_option,
                               'control_build_spu2_option': mode, 'native_report_SHA256': digest(native_file),
                               'verified_report_SHA256': digest(report_file)})
        reports.append(report)
        receipt = state / 'games' / native['receipt']['game_id'] / 'build-gs.json'
        profiles.append((receipt, list(native['frozen_cache'])))
    incremental_work = study / 'incremental'
    package_default = native_gs.get('default_backend_changed', False)
    incremental_spu2 = None if package_default else 'pcsx2'
    run_with_vcvars('consumer-native-incremental',
                    [*consumer_command(project, executable, source_archive, incremental_work,
                                       spu2_option=incremental_spu2, package_default=package_default),
                     '--dependency-archives', dependency_archives, '--supervisor', instruments['supervisor']])
    incremental = verify_consumer_result(project, executable, source_archive, incremental_work, 'direct3d12',
                                         spu2_option=incremental_spu2, package_default=package_default)
    mfifo = None
    if not args.upgrade:
        script = project / 'scripts/package_mfifo_smoke.py'
        report_file = study / 'mfifo/result.json'
        run_with_vcvars('consumer-native-mfifo',
                        [sys.executable, script, '--project', project, '--work', report_file.parent,
                         '--supervisor', instruments['supervisor']])
        report = json.loads(report_file.read_text(encoding='utf-8'))
        if (report.get('passed') is not True or report['platform'] != 'windows-x86_64' or
                report['backend'] != 'direct3d12' or report['package_native_default'] is not package_default or
                report['launcher_SHA256'] != digest(executable) or report['proof_script_SHA256'] != digest(script)):
            raise RuntimeError('MFIFO report does not bind the extracted Windows package')
        mfifo = {'report': report, 'report_SHA256': digest(report_file),
                 'retained_report': 'native-reports/mfifo/result.json'}
    doctor = run('consumer-native-doctor', [*cli, 'doctor'], project)
    if 'Native generators: adapted-verified' not in doctor or diagnostic_state.exists():
        raise RuntimeError('Actual packaged native generators were not verified without state writes')
    if (consumer / 'unused-cargo').exists() or (consumer / 'unused-target').exists():
        raise RuntimeError('Windows consumer invoked a Rust build')
    for name, before in frozen.items():
        target = package_member(project, name)
        if before != {'SHA256': digest(target), 'bytes': target.stat().st_size, 'mtime_ns': target.stat().st_mtime_ns}:
            raise RuntimeError('Original Windows source archive changed: ' + name)
    if manifests != {path: (digest(path), path.stat().st_mtime_ns) for path in manifests}:
        raise RuntimeError('Windows consumer changed packaged title profiles')
    if instruments_frozen != {name: (digest(path), path.stat().st_mtime_ns) for name, path in instruments.items()}:
        raise RuntimeError('Windows consumer changed external CI instruments or installed vcvars')
    proof = {'platform': 'windows-x86_64', 'reports': reports, 'report_identity': native_reports,
            'extracted_CLI_SHA256': digest(executable), 'native_compiler_cache_initially_absent': True,
            'fresh_package_owned_dependencies_and_AOT': True, 'consumer_Rust_build_required': False,
            'native_GS_sources_from_package': True,
            'pinned_original_source_archives_preserved': frozen,
            'packaged_title_profiles_SHA256_mtime_preserved': True,
            'external_CI_instruments': {name: {'SHA256': value[0], 'path': str(instruments[name])}
                                        for name, value in instruments_frozen.items()},
            'physical_or_retail_or_clean_install_qualified': False}
    if mfifo is not None:
        proof['mfifo'] = mfifo
    return proof, profiles, incremental
