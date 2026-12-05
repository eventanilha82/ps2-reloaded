"""Exercise manual reapplication of an owned standalone candidate archive."""
import json
from pathlib import Path
import re
import shutil
import sys
import tempfile
import zipfile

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


def profile_context(owned_root, profile):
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
        card.parent.mkdir(parents=True, exist_ok=True)
        # Erased synthetic card, including the spare bytes of each 512-byte page.
        with card.open('xb') as output:
            output.write(b'\xff' * (528 * 16384))
    return state, receipt, card, cache


def cached_boot(project, launcher, context, work, run, label):
    state, receipt, card, _ = context
    game, backend, mixer = receipt['build']['game_id'], receipt['backend'], receipt['spu2']
    cli = [str(launcher), '--project', str(project), '--state-dir', str(state)]
    run(label + '-verify', [*cli, 'verify', game, '--native-gs'], project, seconds=90)
    logs = state / 'logs'
    previous = set(logs.glob('*.log'))
    run(label, [*cli, 'run', game, '--native-gs', '--headless', '--scale', '1', '--frames', '8',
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


def check(archive, archive_sha, project, metadata, profiles, marker, work, run, *, owned_root):
    """Model a short copy, then reapply the exact archive over the prepared installation."""
    if not profiles or digest(archive) != archive_sha:
        raise RuntimeError('Recovery requires a verified archive and at least one cached profile')
    launcher_name = metadata.get('launcher', 'bin/ps2-reloaded')
    launcher = package_member(project, launcher_name)
    platform = metadata['platform']
    contexts = [profile_context(owned_root, profile) for profile in profiles]
    preserved = {owned_file(project, marker)}
    for _, _, card, files in contexts:
        preserved.update(files | {card})
    frozen = {file: stamp(file) for file in preserved}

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

    fields = ('backend', 'spu2', 'cycles')
    if (any(any(left[field] != right[field] for field in fields) for left, right in zip(before, after)) or
            frozen != {file: stamp(file) for file in preserved} or digest(archive) != archive_sha):
        raise RuntimeError('Reapplication changed the cached boot, persistent files or archive')
    return {'same_archive_reapplied': True, 'partial_launcher_bytes': copied, 'cached_boot_frames': 8,
            'actual_partial_install_rejected': True, 'preserved_cached_and_persistent_files': len(frozen),
            'preserved_SHA256_and_mtime': True, 'before': before, 'after': after}
