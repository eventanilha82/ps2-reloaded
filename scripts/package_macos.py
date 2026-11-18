#!/usr/bin/env python3
"""Build a local macOS ARM64 framework candidate, without game/build state."""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import shutil
import stat
import subprocess
import sys
import zipfile
import time
import tomllib

sys.dont_write_bytecode = True
from repo_check import check
from workspace_paths import private_path

ROOT = Path(__file__).resolve().parents[1]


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


def package_member(root, name):
    try:
        return private_path(root, name, directory=False)
    except ValueError as error:
        raise ValueError(f'Unsafe package member: {name}') from error


def verify(directory, *, installed=False):
    root = directory.resolve()
    metadata = json.loads(package_member(root, 'package.json').read_text())
    if (metadata.get('schema') != 1 or metadata['platform'] != 'macos-aarch64' or
            metadata['signing'] != 'ad-hoc-local' or metadata['notarized'] is not False):
        raise ValueError('Unsupported package identity')
    expected = metadata['files']
    if not installed:
        actual = {str(p.relative_to(root)) for p in root.rglob('*') if p.is_file() or p.is_symlink()}
        if actual != set(expected) | {'package.json'}:
            raise ValueError('Package has missing or unexpected files')
    for name, details in expected.items():
        path = package_member(root, name)
        if (not path.is_file() or digest(path) != details['sha256'] or
                stat.S_IMODE(path.stat().st_mode) != details['mode']):
            raise ValueError(f'Package integrity differs: {name}')
    if 'native_gs' in metadata:
        if not {'third_party/pins.toml', 'native/gs_wgpu/source.json'} <= expected.keys():
            raise ValueError('Native GS package is missing its source inventory')
        native = native_gs_metadata(root)
        if metadata['native_gs'] != native or any(
                expected.get(name, {}).get('sha256') != checksum
                for name, checksum in native['files'].items()):
            raise ValueError('Native GS package identity differs from pinned inputs')
    return metadata


def rust_notices(destination):
    result = subprocess.run([str(ROOT / 'scripts/cargo.sh'), 'metadata', '--locked', '--offline',
                             '--format-version', '1', '--filter-platform', 'aarch64-apple-darwin'],
                            cwd=ROOT, capture_output=True, text=True, check=True, timeout=60)
    metadata = json.loads(result.stdout)
    resolved = {node['id'] for node in metadata['resolve']['nodes']}
    notices = []
    extras = json.loads((ROOT / 'licenses/rust-extra-notices.json').read_text())['notices']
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
                                                       '--show-toplevel'], text=True).strip())
            revision = subprocess.check_output(['git', '-C', str(notice_root), 'rev-parse',
                                                'HEAD'], text=True).strip()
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
            notice_root = ROOT / 'licenses'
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
            terms = ROOT / 'licenses' / extra['terms_file']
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


def native_gs_metadata(root):
    """Describe only the pinned, open-source GS archive and matching shaders."""
    pins = tomllib.loads((root / 'third_party/pins.toml').read_text())
    metal = pins['gs_metal']
    source = next(pin for pin in pins['reference'] if pin['name'] == 'pcsx2-gs-metal-proof')
    recipe = json.loads((root / 'native/gs_wgpu/source.json').read_text())
    if (metal['source_commit'] != source['commit'] or
            metal['version'] != source['version'] or
            recipe['pcsx2_commit'] != source['commit'] or
            recipe['archive_sha256'] != source['source_sha256']):
        raise ValueError('Native GS source/shader revisions differ from the pinned recipe')
    directory = Path(metal['package_resources_dir'])
    if (directory.is_absolute() or not directory.parts or '..' in directory.parts or
            set(metal['files']) != {'default.metallib', 'Metal22.metallib', 'Metal23.metallib'}):
        raise ValueError('Invalid native GS packaged resource inventory')
    archive = 'share/gs-source/pcsx2-source.tar.gz'
    files = {archive: source['source_sha256']}
    files.update({str(directory / name): expected for name, expected in metal['files'].items()})
    return {'backend': 'metal', 'experimental': True, 'version': source['version'],
            'source_commit': source['commit'], 'source_url': source['source_url'],
            'license': source['license'], 'source_archive': archive,
            'metal_resource_directory': str(directory), 'files': files,
            'build_headers_libraries_bundled': False, 'default_backend_changed': False}


def native_gs_inputs(root, archive):
    metadata = native_gs_metadata(root)
    pins = tomllib.loads((root / 'third_party/pins.toml').read_text())
    metal = pins['gs_metal']
    packaged = private_path(root, metal['package_resources_dir'])
    if packaged.exists():
        if {p.name for p in packaged.iterdir()} != set(metal['files']):
            raise ValueError('Packaged Metal resource inventory differs from its pin')
        resource_source = packaged
    else:
        resource_source = root / metal['resources_dir']
    rows = [(Path(archive).absolute(), metadata['source_archive'],
             metadata['files'][metadata['source_archive']])]
    rows += [(resource_source / name, str(Path(metadata['metal_resource_directory']) / name), expected)
             for name, expected in metal['files'].items()]
    for source, name, expected in rows:
        if (source.is_symlink() or not source.is_file() or
                not 0 < source.stat().st_size <= 64 * 1024 * 1024 or digest(source) != expected):
            raise ValueError(f'Native GS package input differs from its pin: {name}')
    return metadata, rows


def copy_native_gs_inputs(rows, output):
    for source, name, expected in rows:
        destination = output / name
        if destination.exists() or destination.is_symlink():
            raise ValueError(f'Native GS package member already exists: {name}')
        copy_regular(source, destination)
        if digest(source) != expected or digest(destination) != expected:
            raise ValueError(f'Native GS input changed during packaging: {name}')


def validate_output_paths(root):
    for relative in ['.work/m7-package', 'dist', '.cache/cargo', 'target']:
        private_path(root, relative)
    private_path(root, '.work/.task-created', directory=False)


def build(gs_source_archive=None):
    if sys.platform != 'darwin' or platform.machine() != 'arm64':
        raise ValueError('This package requires an actual macOS ARM64 host')
    validate_output_paths(ROOT)
    native = native_gs_inputs(ROOT, gs_source_archive) if gs_source_archive else None
    names, errors = check(ROOT)
    if errors:
        raise ValueError('\n'.join(errors))
    subprocess.run([str(ROOT / 'scripts/cargo.sh'), 'build', '--release', '--locked',
                    '-p', 'ps2-reloaded'], cwd=ROOT, check=True, timeout=600)
    binary = ROOT / 'target/release/ps2-reloaded'
    if subprocess.check_output(['/usr/bin/lipo', '-archs', str(binary)], text=True).strip() != 'arm64':
        raise ValueError('Build the ARM64 release launcher first')
    dependencies = subprocess.check_output(['/usr/bin/otool', '-L', str(binary)], text=True).splitlines()[1:]
    if any(not line.strip().startswith(('/usr/lib/', '/System/Library/')) for line in dependencies):
        raise ValueError('Launcher links an unbundled non-system library')
    work = ROOT / '.work/m7-package' / str(time.time_ns())
    output = work / 'ps2-reloaded-macos-arm64'
    output.mkdir(parents=True)
    with (ROOT / '.work/.task-created').open('a') as log:
        log.write(str(work.relative_to(ROOT)) + '\n')
    # Publication policy rejects ignored data, game suffixes, generated units,
    # disguised native executables, personal paths and unreviewed symlinks.
    for name in names:
        copy_regular(ROOT / name, output / name)
    if native:
        copy_native_gs_inputs(native[1], output)
    copy_regular(binary, output / 'bin/ps2-reloaded')
    subprocess.run(['/usr/bin/codesign', '--force', '--sign', '-', str(output / 'bin/ps2-reloaded')],
                   check=True, timeout=30)
    subprocess.run(['/usr/bin/codesign', '--verify', '--strict', str(output / 'bin/ps2-reloaded')],
                   check=True, timeout=30)
    wrapper = output / 'ps2-reloaded'
    wrapper.write_text('#!/bin/sh\nset -eu\nROOT="$(cd "$(dirname "$0")" && pwd)"\nexec "$ROOT/bin/ps2-reloaded" --project "$ROOT" "$@"\n')
    wrapper.chmod(0o755)
    notices = rust_notices(output)
    commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
    dirty = bool(subprocess.check_output(['git', 'status', '--porcelain'], cwd=ROOT))
    files = {str(p.relative_to(output)): {'sha256': digest(p), 'mode': stat.S_IMODE(p.stat().st_mode)}
             for p in sorted(output.rglob('*')) if p.is_file()}
    metadata = {'schema': 1, 'platform': 'macos-aarch64', 'source_commit': commit,
                'source_worktree_dirty': dirty, 'signing': 'ad-hoc-local', 'notarized': False,
                'scope': 'Framework candidate. Requires local pinned native dependencies and the player own inputs. No game compatibility certification.',
                'rust_notices': notices, 'files': files}
    if native:
        metadata['native_gs'] = native[0]
    (output / 'package.json').write_text(json.dumps(metadata, indent=2, ensure_ascii=False) + '\n')
    verify(output)
    (ROOT / 'dist').mkdir(exist_ok=True)
    archive = ROOT / 'dist' / f'ps2-reloaded-macos-arm64-{work.name}.zip'
    with zipfile.ZipFile(archive, 'x', compression=zipfile.ZIP_DEFLATED) as bundle:
        for path in sorted(output.rglob('*')):
            if path.is_file():
                bundle.write(path, arcname=str(Path(output.name) / path.relative_to(output)))
    summary = {'directory': str(output.relative_to(ROOT)), 'archive': str(archive.relative_to(ROOT)),
               'sha256': digest(archive), 'bytes': archive.stat().st_size,
               'source_commit': commit, 'source_worktree_dirty': dirty,
               'signing': 'ad-hoc-local', 'notarized': False, 'files': len(files),
               'native_gs_inputs': native is not None}
    (work / 'result.json').write_text(json.dumps(summary, indent=2) + '\n')
    print(json.dumps(summary))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--verify', type=Path, help='Verify an untouched extracted candidate')
    mode.add_argument('--verify-installed', type=Path,
                      help='Verify installed payload without scanning build/save data')
    mode.add_argument('--gs-source-archive', type=Path,
                      help='Include the pinned GS source archive and matching installed Metal shaders')
    args = parser.parse_args()
    if args.verify or args.verify_installed:
        metadata = verify(args.verify or args.verify_installed, installed=bool(args.verify_installed))
        scope = 'Installed payload' if args.verify_installed else 'Package'
        print(f'{scope} integrity passed: {len(metadata["files"])} files; {metadata["signing"]}; notarized=false')
    else:
        build(args.gs_source_archive)


if __name__ == '__main__':
    main()
