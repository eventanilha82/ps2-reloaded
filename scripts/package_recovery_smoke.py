"""Exercise manual recovery and upgrades on owned standalone installations."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import sys
import tarfile
import tempfile
import zipfile

sys.dont_write_bytecode = True
from package_common import digest, package_member


def extract_candidate(archive, destination, platform, run, label):
    if platform == 'macos-aarch64':
        run(label, ['/usr/bin/ditto', '-xk', str(archive), str(destination)], destination)
    elif platform == 'windows-x86_64':
        with zipfile.ZipFile(archive) as bundle:
            bundle.extractall(destination)
    else:
        run(label, ['tar', '-xzf', str(archive), '-C', str(destination), '--no-same-owner'], destination)


def owned_file(root, path):
    member = package_member(root, Path(path).relative_to(root).as_posix())
    if not member.is_file():
        raise RuntimeError(f'Missing recovery input: {member.name}')
    return member


def stamp(path):
    return digest(path), path.stat().st_mtime_ns


def profile_context(owned_root, profile, *, require_card=False):
    receipt_path, files = profile
    receipt_path = owned_file(owned_root, receipt_path)
    state = receipt_path.parents[2]
    receipt = json.loads(receipt_path.read_text(encoding='utf-8'))
    game = receipt['build']['game_id']
    if receipt_path != state / 'games' / game / 'build-gs.json':
        raise RuntimeError('Recovery profile does not match its selected native receipt')
    cache = {owned_file(owned_root, path) for path in files}
    if len(cache) != 5 or receipt_path not in cache:
        raise RuntimeError('Recovery proof requires the same five verified AOT files')
    saves = Path(receipt['build']['save_dir'])
    if saves != state / 'saves' / game / receipt['build']['elf_sha256']:
        raise RuntimeError('Recovery save directory differs from the selected profile')
    card = package_member(owned_root, (saves / 'card.ps2').relative_to(owned_root).as_posix())
    if not card.exists():
        if require_card:
            raise RuntimeError('Upgrade proof requires an existing memory card')
        card.parent.mkdir(parents=True, exist_ok=True)
        # Erased synthetic card, including the spare bytes of each 512-byte page.
        with card.open('xb') as output:
            output.write(b'\xff' * (528 * 16384))
    if card.stat().st_nlink != 1:
        raise RuntimeError('The test memory card must not be hardlinked')
    return state, receipt, card, cache


def cached_boot(project, launcher, context, work, run, label):
    state, receipt, card, _ = context
    game, backend, mixer = receipt['build']['game_id'], receipt['backend'], receipt['spu2']
    logs = package_member(state, 'logs', directory=True)
    for name in ('launcher.log', f'locks/{game}.lock'):
        output = package_member(state, name)
        if output.exists() and output.stat().st_nlink != 1:
            raise RuntimeError(f'Cached boot output must not be hardlinked: {name}')
    cli = [str(launcher), '--project', str(project), '--state-dir', str(state)]
    metadata = json.loads(package_member(project, 'package.json').read_text(encoding='utf-8'))
    selection = [] if metadata.get('native_gs', {}).get('default_backend_changed') else ['--native-gs']
    run(label + '-verify', [*cli, 'verify', game, *selection], project, seconds=90)
    previous = set(logs.glob('*.log'))
    run(label, [*cli, 'run', game, *selection, '--headless', '--scale', '1', '--frames', '8',
                '--timeout', '30'], project, seconds=60)
    added = set(logs.glob('*.log')) - previous
    if len(added) != 1:
        raise RuntimeError('Recovery boot did not produce one new native log')
    log, = added
    text = log.read_text(encoding='utf-8')
    stops = re.findall(r'^\[ee\] stopped after 8 frames, (\d+) cycles: frame limit reached$', text, re.M)
    cards = re.findall(r'^\[mc\] card in slot 1: (.+)$', text, re.M)
    # The proof has already created or frozen the card, so the logger must
    # identify that file without the suffix used for a new card.
    if len(cards) != 1 or not Path(cards[0]).is_absolute() or Path(cards[0]).resolve() != card.resolve():
        raise RuntimeError(f'Recovery boot did not mount the preserved card: {log.name}')
    required = (f'internal scale: requested=1 effective=1 backend=GS/{backend}',
                f'[spu2] backend={mixer}', '[aot] vu1_interpreted_calls=0',
                '[host-lifecycle] GS and surface destroyed on owner',
                f'EXPLICIT_STOP: AOT GS/{backend} returned result=0')
    if (len(stops) != 1 or int(stops[0]) <= 0 or any(marker not in text for marker in required) or
            any(marker in text for marker in ('HOST_ERROR:', 'UNSUPPORTED_HOST_CALL:', 'no translated code'))):
        raise RuntimeError(f'Unexpected stop in recovery boot: {log.name}')
    shutil.copyfile(log, work / (label + '-native.log'))
    return {'backend': backend, 'spu2': mixer, 'cycles': int(stops[0]), 'log_SHA256': digest(log)}


def freeze_profiles(owned_root, project, profiles, marker, *, require_card=False):
    contexts = [profile_context(owned_root, profile, require_card=require_card) for profile in profiles]
    preserved = {owned_file(project, marker)}
    for _, _, card, files in contexts:
        preserved.update(files | {card})
    return contexts, {file: stamp(file) for file in preserved}


def assert_preserved(before, after, frozen, archive, archive_sha):
    fields = ('backend', 'spu2', 'cycles')
    if ([tuple(row[field] for field in fields) for row in before] !=
            [tuple(row[field] for field in fields) for row in after] or
            frozen != {file: stamp(file) for file in frozen} or digest(archive) != archive_sha):
        raise RuntimeError('Package update changed the cached boot, persistent files or input archive')


def check(archive, archive_sha, project, metadata, profiles, marker, work, run, *, owned_root):
    """Model a short copy, then reapply the exact archive over the prepared installation."""
    if not profiles or digest(archive) != archive_sha:
        raise RuntimeError('Recovery requires a verified archive and at least one cached profile')
    launcher_name = metadata.get('launcher', 'bin/ps2-reloaded')
    launcher = package_member(project, launcher_name)
    platform = metadata['platform']
    contexts, frozen = freeze_profiles(owned_root, project, profiles, marker)

    with tempfile.TemporaryDirectory(prefix='repair-input-', dir=project.parent) as temporary:
        destination = Path(temporary)
        extract_candidate(archive, destination, platform, run, 'recovery-extract-input')
        incoming = destination / project.name
        verifier = [sys.executable, str(incoming / 'scripts/package_framework.py')]
        run('recovery-verify-input', [*verifier, '--verify', str(incoming)], destination)
        if digest(incoming / 'package.json') != digest(project / 'package.json'):
            raise RuntimeError('Recovery input inventory differs from the prepared installation')
        before = [cached_boot(project, launcher, context, work, run, f'recovery-before-{index}')
                  for index, context in enumerate(contexts, 1)]
        clean_launcher = package_member(incoming, launcher_name)
        copied = clean_launcher.stat().st_size // 2
        with clean_launcher.open('rb') as source, launcher.open('wb') as target:
            target.write(source.read(copied))
        if not 0 < copied == launcher.stat().st_size < clean_launcher.stat().st_size:
            raise RuntimeError('Interrupted copy did not leave the expected partial launcher')
        failure = run('recovery-partial-refused', [*verifier, '--verify-installed', str(project)],
                      destination, expected=1)
        stderr = work / 'recovery-partial-refused.stderr'
        if stderr.exists():
            failure += stderr.read_text(encoding='utf-8')
        if 'Package integrity differs: ' + launcher_name not in failure:
            raise RuntimeError('Partial copy was refused for another reason')
        if digest(archive) != archive_sha:
            raise RuntimeError('Recovery archive changed before reapplication')
        extract_candidate(archive, project.parent, platform, run, 'recovery-reapply')
        run('recovery-verify-installed', [*verifier, '--verify-installed', str(project)], destination)
        after = [cached_boot(project, launcher, context, work, run, f'recovery-after-{index}')
                 for index, context in enumerate(contexts, 1)]

    assert_preserved(before, after, frozen, archive, archive_sha)
    return {'same_archive_reapplied': True, 'partial_launcher_bytes': copied, 'cached_boot_frames': 8,
            'actual_partial_install_rejected': True, 'preserved_cached_and_persistent_files': len(frozen),
            'preserved_SHA256_and_mtime': True, 'before': before, 'after': after}


def check_upgrade(archive, archive_sha, project, previous, next_revision, profiles, marker, work, run, *, owned_root):
    """Migrate a disposable installed predecessor to a different verified candidate."""
    if not profiles or digest(archive) != archive_sha:
        raise RuntimeError('Upgrade requires a verified archive and at least one cached profile')
    installed_root = package_member(owned_root, project.relative_to(owned_root).as_posix(), directory=True)
    installed_catalog = package_member(installed_root, 'package.json')
    if json.loads(installed_catalog.read_text(encoding='utf-8')) != previous:
        raise RuntimeError('Installed predecessor differs from its verified archive inventory')
    launcher_name = previous.get('launcher', 'bin/ps2-reloaded')
    launcher = package_member(installed_root, launcher_name)
    target = previous['platform']
    before_revision = previous['source_commit']
    with tempfile.TemporaryDirectory(prefix='upgrade-input-', dir=installed_root.parent) as temporary:
        destination = Path(temporary)
        extract_candidate(archive, destination, target, run, 'upgrade-extract-input')
        incoming = destination / installed_root.name
        catalog = package_member(incoming, 'package.json')
        replacement = json.loads(catalog.read_text(encoding='utf-8'))
        after_revision = replacement.get('source_commit', '')
        if (replacement.get('platform') != target or after_revision != next_revision or
                replacement.get('launcher', 'bin/ps2-reloaded') != launcher_name or
                any(not re.fullmatch(r'[a-f0-9]{40}', revision) for revision in (before_revision, after_revision)) or
                before_revision == after_revision or previous.get('source_worktree_dirty') is not False or
                replacement.get('source_worktree_dirty') is not False):
            raise RuntimeError('Upgrade requires two clean revisions of the same native package')
        verifier = [sys.executable, str(package_member(incoming, 'scripts/package_framework.py'))]
        run('upgrade-verify-input', [*verifier, '--verify', str(incoming)], destination, seconds=90)
        run('upgrade-verify-predecessor', [*verifier, '--verify-installed', str(installed_root)], destination, seconds=90)
        old, new = previous['files'], replacement['files']
        added, retired = new.keys() - old.keys(), old.keys() - new.keys()
        changed = {name for name in old.keys() & new.keys() if old[name] != new[name]}
        if not (changed or added):
            raise RuntimeError('Mixed-manifest proof requires an added or changed managed file')
        destinations = {name: package_member(installed_root, name) for name in changed | added | retired}
        if any(destinations[name].exists() for name in added):
            raise RuntimeError('New managed files collide with existing installation content')
        marker = owned_file(installed_root, marker)
        contexts, frozen = freeze_profiles(installed_root, installed_root, profiles, marker, require_card=True)
        if marker.stat().st_nlink != 1 or any(
                ancestor.samefile(state) for state, _, _, _ in contexts for ancestor in marker.parents):
            raise RuntimeError('Upgrade marker must be independent and outside the native state directories')
        private = {file.relative_to(installed_root).as_posix().casefold() for file in frozen}
        managed = {name.casefold() for name in old.keys() | new.keys() | {'package.json'}}
        if private & managed:
            raise RuntimeError('Managed files overlap a protected cache, card or marker')
        before = [cached_boot(installed_root, launcher, context, work, run, f'upgrade-before-{index}')
                  for index, context in enumerate(contexts, 1)]
        mixed = destination / 'mixed-package.json'
        shutil.copy2(catalog, mixed)
        mixed.replace(installed_catalog)
        failure = run('upgrade-mixed-refused', [*verifier, '--verify-installed', str(installed_root)],
                      destination, expected=1, seconds=90)
        stderr = work / 'upgrade-mixed-refused.stderr'
        if stderr.exists():
            failure += stderr.read_text(encoding='utf-8')
        if not any(f'Package integrity differs: {name}' in failure for name in changed | added):
            raise RuntimeError('Input mixed from two revisions was refused for another reason')
        for name in sorted(changed | added):
            target_file = destinations[name]
            target_file.parent.mkdir(parents=True, exist_ok=True)
            package_member(incoming, name).replace(target_file)
        for name in sorted(retired):
            retired_file = destination / 'retired' / name
            retired_file.parent.mkdir(parents=True, exist_ok=True)
            destinations[name].replace(retired_file)
        after_verifier = [sys.executable, str(package_member(installed_root, 'scripts/package_framework.py'))]
        run('upgrade-verify-installed', [*after_verifier, '--verify-installed', str(installed_root)],
            installed_root, seconds=90)
        after = [cached_boot(installed_root, launcher, context, work, run, f'upgrade-after-{index}')
                 for index, context in enumerate(contexts, 1)]
    assert_preserved(before, after, frozen, archive, archive_sha)
    return {'from_source': before_revision, 'to_source': after_revision, 'platform': target,
            'from_launcher_SHA256': old[launcher_name]['sha256'], 'to_launcher_SHA256': new[launcher_name]['sha256'],
            'mixed_manifest_rejected': True, 'changed_managed_files': len(changed), 'added_managed_files': len(added),
            'retired_managed_files': len(retired), 'cached_boot_frames': 8,
            'preserved_cached_and_persistent_files': len(frozen), 'preserved_SHA256_and_mtime': True,
            'before': before, 'after': after}


def read_archive_catalog(archive, root_name, target):
    member = root_name + '/package.json'
    if target == 'linux-x86_64':
        with tarfile.open(archive, 'r:gz') as bundle, bundle.extractfile(member) as data:
            return json.load(data)
    with zipfile.ZipFile(archive) as bundle, bundle.open(member) as data:
        return json.load(data)


def main():
    parser = argparse.ArgumentParser(description='Qualify two native candidates on a disposable predecessor installation.')
    parser.add_argument('--previous', type=Path, required=True, help='Verified predecessor candidate and receipt directory')
    parser.add_argument('--candidate', type=Path, required=True, help='Verified replacement candidate and receipt directory')
    parser.add_argument('--project', type=Path, required=True, help='Prepared disposable predecessor installation')
    parser.add_argument('--receipt', type=Path, action='append', required=True, help='Owned native build-gs.json (repeatable)')
    parser.add_argument('--marker', type=Path, required=True, help='Existing disposable marker in the prepared installation')
    parser.add_argument('--work', type=Path, required=True, help='Fresh directory for results and bounded process logs')
    parser.add_argument('--supervisor', type=Path, help='Existing Windows build-Job adapter')
    args = parser.parse_args()

    from package_candidate import verify
    from package_framework import native_platform

    previous_directory, candidate_directory = args.previous.resolve(), args.candidate.resolve()
    work = args.work.resolve()
    for directory in (previous_directory, candidate_directory):
        if work.is_relative_to(directory):
            parser.error('--work must be outside both candidate directories')
        if directory.is_dir() and any(ancestor.is_dir() and ancestor.samefile(directory)
                                      for ancestor in (work, *work.parents)):
            parser.error('--work must be outside both candidate directories')
    supplied_project = args.project.absolute()
    owned_root = supplied_project.parent.resolve(strict=True)
    project = package_member(owned_root, supplied_project.name, directory=True)
    target = native_platform()
    previous, candidate = (verify(directory) for directory in (previous_directory, candidate_directory))
    if any(receipt['platform'] != target for receipt in (previous, candidate)):
        parser.error('Both candidates must match the current native platform')
    if (os.name == 'nt') != bool(args.supervisor):
        parser.error('--supervisor is required on Windows only')
    before_archive = previous_directory / previous['candidate']['file']
    archive = candidate_directory / candidate['candidate']['file']
    before = read_archive_catalog(before_archive, project.name, target)
    if before.get('platform') != target or before.get('source_commit') != previous['source_commit']:
        raise RuntimeError('Predecessor archive differs from its producer receipt')

    def project_input(path):
        absolute = path.absolute()
        if absolute.is_relative_to(supplied_project):
            absolute = project / absolute.relative_to(supplied_project)
        return owned_file(project, absolute)

    marker = project_input(args.marker)
    work.mkdir(parents=True, exist_ok=False)
    environment = {key: value for key, value in os.environ.items() if not key.startswith(('PS2_', 'SDL_'))}
    environment.update(PYTHONDONTWRITEBYTECODE='1', PYTHONUTF8='1', REA_NO_FETCH='1',
                       SDL_AUDIODRIVER='dummy', PS2_VU_JIT='0')
    if os.name == 'nt' and 'PS2_GS_ADAPTER' in os.environ:
        environment['PS2_GS_ADAPTER'] = os.environ['PS2_GS_ADAPTER']
    profiles = []
    for name in args.receipt:
        receipt = project_input(name)
        build = json.loads(receipt.read_text(encoding='utf-8'))['build']
        runner = Path(build['runner'])
        stage = Path(build['build_log']).parent
        aot = 'b/ps2game.lib' if os.name == 'nt' else f"build/native-{build['game_id']}/libps2game.a"
        profiles.append((receipt, [receipt, runner, Path(build['elf']), runner.parent / 'origin.json', stage / aot]))

    def run(label, argv, cwd, expected=0, seconds=60):
        if os.name == 'nt':
            from native_test_process import windows_job
            record, output = windows_job(args.supervisor.resolve(), label, argv, cwd, work, environment, seconds)
            record['expected_exit'] = expected
            (work / (label + '-process.json')).write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
            if record['exit'] != expected:
                raise RuntimeError(f'{label} exited {record["exit"]}: {output[-2000:]}')
        else:
            from ee_reference_smoke import bounded
            output = bounded(argv, work, environment, label, seconds, cwd=cwd, expected_exit=expected)
            record = json.loads((work / (label + '-process.json')).read_text(encoding='utf-8'))
            if record['reaped'] is not True or record['group_absent'] is not True or record['forced_kill'] is not False:
                raise RuntimeError(f'{label} did not close its own process group')
        return output

    result = check_upgrade(archive, candidate['candidate']['SHA256'], project, before, candidate['source_commit'],
                           profiles, marker, work, run, owned_root=owned_root)
    if digest(before_archive) != previous['candidate']['SHA256']:
        raise RuntimeError('Verified predecessor archive changed')
    result.update(from_archive_SHA256=previous['candidate']['SHA256'], to_archive_SHA256=candidate['candidate']['SHA256'],
                  supervised_commands=len(list(work.glob('*-process.json'))),
                  process_supervision='native-build-job' if os.name == 'nt' else 'bounded-posix-group', passed=True)
    (work / 'result.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
