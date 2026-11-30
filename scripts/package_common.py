"""Shared source payload, license notices and package-integrity contract."""
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import stat
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
from workspace_paths import private_path


def digest(path):
    value = hashlib.sha256()
    with path.open('rb') as source:
        for block in iter(lambda: source.read(1024 * 1024), b''):
            value.update(block)
    return value.hexdigest()


def copy_regular(source, destination):
    if source.is_symlink() or not source.is_file():
        raise ValueError(f'Package input must be a regular file: {source.name}')
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, destination)
    destination.chmod(0o755 if source.stat().st_mode & 0o111 else 0o644)


def package_member(root, name, *, directory=False):
    try:
        path = PurePosixPath(name)
        if (not isinstance(name, str) or not name or '\\' in name or ':' in name or
                path.is_absolute() or path.as_posix() != name or '..' in path.parts):
            raise ValueError('Package paths must be canonical relative POSIX names')
        result = private_path(root, name, directory=directory)
        # Windows junctions and other reparse points must not redirect inventory reads.
        current = root
        for component in ('.', *path.parts):
            current = current / component
            if current.exists() and getattr(current.lstat(), 'st_file_attributes', 0) & getattr(
                    stat, 'FILE_ATTRIBUTE_REPARSE_POINT', 0):
                raise ValueError('Package member contains a reparse point')
        return result
    except ValueError as error:
        raise ValueError(f'Unsafe package member: {name}') from error


def file_inventory(root, *, windows=False):
    files = {}
    for path in sorted(root.rglob('*')):
        if path.is_file():
            details = {'sha256': digest(path)}
            if windows:
                # Windows chmod does not implement POSIX execute bits or ACLs.
                details['readonly'] = not bool(path.stat().st_mode & stat.S_IWRITE)
            else:
                details['mode'] = stat.S_IMODE(path.stat().st_mode)
            files[path.relative_to(root).as_posix()] = details
    return files


def verify_inventory(root, expected, *, installed=False, windows=False):
    if not installed:
        actual = {p.relative_to(root).as_posix() for p in root.rglob('*')
                  if p.is_file() or p.is_symlink()}
        if actual != set(expected) | {'package.json'}:
            raise ValueError('Package has missing or unexpected files')
    for name, details in expected.items():
        path = package_member(root, name)
        if not path.is_file() or digest(path) != details['sha256']:
            raise ValueError(f'Package integrity differs: {name}')
        if windows:
            permissions_equal = details['readonly'] == (not bool(path.stat().st_mode & stat.S_IWRITE))
        else:
            permissions_equal = stat.S_IMODE(path.stat().st_mode) == details['mode']
        if not permissions_equal:
            raise ValueError(f'Package integrity differs: {name}')


def release_cargo_environment(root, target, cargo, *, env=None):
    """Use stable Rust diagnostic paths for packaged launchers."""
    environment = dict(os.environ if env is None else env)
    # Let Cargo compose environment, target/cfg and build flags from the
    # producer's cwd before appending the remap in its encoded flag format.
    with tempfile.TemporaryDirectory(prefix='ps2-reloaded flags ') as temporary:
        probe = Path(temporary)
        manifest = probe / 'Cargo.toml'
        manifest.write_text('[package]\nname = "package-flags"\nversion = "0.0.0"\n'
                            'edition = "2024"\n[lib]\npath = "lib.rs"\n[workspace]\n', encoding='utf-8')
        (probe / 'lib.rs').touch()
        (probe / 'build.rs').write_text(
            'fn main() {\n'
            '    let flags = std::env::var("CARGO_ENCODED_RUSTFLAGS").unwrap_or_default();\n'
            '    std::fs::write("effective-flags", flags).unwrap();\n'
            '}\n', encoding='utf-8')
        probe_environment = dict(environment, CARGO_BUILD_BUILD_DIR=str(probe / 'build'))
        subprocess.run([*cargo, 'check', '--offline', '--release', '--quiet', '--target', target,
                        '--manifest-path', str(manifest), '--target-dir', str(probe / 'target')],
                       cwd=root, env=probe_environment, check=True, timeout=60)
        flags = (probe / 'effective-flags').read_bytes().decode('utf-8')

    remaps = [f'--remap-path-prefix={prefix}=.' for prefix in dict.fromkeys((str(root), root.as_posix()))]
    environment['CARGO_ENCODED_RUSTFLAGS'] = '\x1f'.join([flags, *remaps] if flags else remaps)
    return environment


def verify_launcher_checkout_path(binary, root):
    image = binary.read_bytes()
    checkout = {str(root), root.as_posix()}
    prefixes = {f'{path}\0' for path in checkout} | {f'{root.as_posix()}/'}
    if str(root) != root.as_posix():
        prefixes.add(f'{root}\\')
    for encoding in ('utf-8', 'utf-16-le'):
        if (any(prefix.encode(encoding) in image for prefix in prefixes) or
                any(image.endswith(path.encode(encoding)) for path in checkout)):
            raise ValueError('Release launcher embeds its checkout path')


def rust_notices(root, destination, target, cargo, *, env=None):
    result = subprocess.run([*cargo, 'metadata', '--locked', '--offline',
                             '--format-version', '1', '--filter-platform', target],
                            cwd=root, env=env, capture_output=True, text=True, encoding='utf-8', check=True, timeout=60)
    metadata = json.loads(result.stdout)
    resolved = {node['id'] for node in metadata['resolve']['nodes']}
    notices = []
    extras = json.loads((root / 'licenses/rust-extra-notices.json').read_text())['notices']
    for package in metadata['packages']:
        if package['id'] not in resolved or package['id'] in metadata['workspace_members']:
            continue
        source = Path(package['manifest_path']).parent
        candidates = sorted(p for p in source.iterdir() if
                            p.name.upper().startswith(('LICENSE', 'COPYING', 'NOTICE', 'COPYRIGHT')))
        if package.get('license_file'):
            candidates.append(source / package['license_file'])
        notice_root = source
        extra = None
        if not candidates and package['source'].startswith('git+'):
            notice_root = Path(subprocess.check_output(['git', '-C', str(source), 'rev-parse',
                                                       '--show-toplevel'], text=True, encoding='utf-8').strip())
            revision = subprocess.check_output(['git', '-C', str(notice_root), 'rev-parse',
                                                'HEAD'], text=True, encoding='utf-8').strip()
            if revision != package['source'].rsplit('#', 1)[-1]:
                raise ValueError('Git notice revision differs from Cargo.lock')
            candidates = sorted(p for p in notice_root.iterdir() if p.name.upper().startswith(
                ('LICENSE', 'COPYING', 'NOTICE', 'COPYRIGHT')))
        if not candidates:
            extra = next((e for e in extras if e['name'] == package['name'] and
                          e['version'] == package['version']), None)
            vcs = json.loads((source / '.cargo_vcs_info.json').read_text())['git']['sha1']
            if not extra or extra['vcs_commit'] != vcs:
                raise ValueError(f'Missing reviewed notices for {package["name"]}')
            notice_root = root / 'licenses'
            path = notice_root / extra['file']
            if digest(path) != extra['sha256']:
                raise ValueError('Extra notice checksum differs')
            candidates = [path]
        candidates = sorted(set(candidates))
        if any(not p.resolve().is_relative_to(notice_root.resolve()) for p in candidates):
            raise ValueError(f'Unsafe notices for {package["name"]}')
        folder = destination / 'licenses/rust' / f'{package["name"]}-{package["version"]}'
        for path in candidates:
            if path.is_dir():
                raise ValueError(f'Review nested notices for {package["name"]}')
            copy_regular(path, folder / path.name)
        if extra:
            terms = root / 'licenses' / extra['terms_file']
            if digest(terms) != extra['terms_sha256']:
                raise ValueError('Selected license terms checksum differs')
            copy_regular(terms, folder / terms.name)
            copy_regular(source / 'Cargo.toml', folder / 'UPSTREAM-CARGO.toml')
            copy_regular(source / 'README.md', folder / 'UPSTREAM-README.txt')
            (folder / 'PROVENANCE.json').write_text(json.dumps({
                **extra, 'authors': package['authors'],
                'declared_license': package['license']}, indent=2) + '\n')
        notices.append({'name': package['name'], 'version': package['version'],
                        'license': package['license'], 'authors': package['authors'], 'notice_files': sorted(p.name for p in folder.iterdir())})
    return notices
