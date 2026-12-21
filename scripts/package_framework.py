#!/usr/bin/env python3
"""Build a framework candidate on its native host, or verify an extracted payload."""
import argparse
import json
import os
from pathlib import Path
import platform
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import time
import tomllib
import zipfile

sys.dont_write_bytecode = True
from package_common import (copy_regular, digest, file_inventory, package_member,
                            release_cargo_environment, rust_notices, verify_inventory,
                            verify_launcher_checkout_path)
from repo_check import check
from workspace_paths import private_path

ROOT = Path(__file__).resolve().parents[1]
TARGETS = {
    'linux-x86_64': ('x86_64-unknown-linux-gnu', 'vulkan', 'bin/ps2-reloaded'),
    'windows-x86_64': ('x86_64-pc-windows-msvc', 'direct3d12', 'bin/ps2-reloaded.exe'),
}
GS_INPUTS = 'share/gs-source'
GS_ARCHIVE = f'{GS_INPUTS}/pcsx2-source.tar.gz'
GS_DEPENDENCIES = f'{GS_INPUTS}/dependencies'
SHADERC_ARCHIVE = 'shaderc-source.tar.gz'
GS_PIN_INPUTS = {'third_party/pins.toml', 'native/gs_wgpu/source.json'}


def native_platform():
    machine = platform.machine().lower()
    if sys.platform == 'darwin' and machine == 'arm64':
        return 'macos-aarch64'
    if machine in ('amd64', 'x86_64'):
        if sys.platform == 'win32':
            return 'windows-x86_64'
        if sys.platform == 'linux':
            return 'linux-x86_64'
    raise ValueError('Build this candidate on a supported native host')


def verify_binary(path, target):
    """Bounded identity check; running the actual CLI remains a separate test."""
    with path.open('rb') as source:
        head = source.read(64)
        if target == 'linux-x86_64':
            if (len(head) != 64 or head[:7] != b'\x7fELF\x02\x01\x01' or
                    struct.unpack_from('<H', head, 18)[0] != 62 or
                    struct.unpack_from('<H', head, 16)[0] not in (2, 3)):
                raise ValueError('Launcher is not an ELF64 x86_64 executable')
        elif target == 'windows-x86_64':
            if len(head) != 64 or head[:2] != b'MZ':
                raise ValueError('Launcher is not a PE32+ AMD64 executable')
            offset = struct.unpack_from('<I', head, 60)[0]
            if not 64 <= offset <= 1024 * 1024:
                raise ValueError('Invalid launcher PE header offset')
            source.seek(offset)
            pe = source.read(26)
            if (len(pe) != 26 or pe[:4] != b'PE\0\0' or
                    struct.unpack_from('<H', pe, 4)[0] != 0x8664 or
                    struct.unpack_from('<H', pe, 24)[0] != 0x20b or
                    not struct.unpack_from('<H', pe, 22)[0] & 2 or
                    struct.unpack_from('<H', pe, 22)[0] & 0x2000):
                raise ValueError('Launcher is not a PE32+ AMD64 executable')
        else:
            raise ValueError('Unsupported launcher target')


def inspect_dependencies(binary, name):
    """Record real imports and ABI versions using installed binary tools."""
    env = dict(os.environ, LC_ALL='C')
    if name == 'linux-x86_64':
        command = shutil.which('readelf')
        if not command:
            raise ValueError('Installed readelf is required to inspect this release CLI')
        args = ['--dynamic', '--version-info', '--program-headers']
    else:
        command = shutil.which('llvm-readobj.exe')
        if not command:
            clang = shutil.which('clang-cl.exe')
            candidate = Path(clang).with_name('llvm-readobj.exe') if clang else None
            if candidate and candidate.is_file():
                command = str(candidate)
        if not command:
            raise ValueError('Installed LLVM llvm-readobj is required to inspect this release CLI')
        args = ['--coff-imports']
    result = subprocess.run([command, *args, str(binary)], check=True, capture_output=True,
                            text=True, encoding='utf-8', env=env, timeout=30)
    if name == 'linux-x86_64':
        libraries = sorted(set(re.findall(r'Shared library: \[([^\]]+)\]', result.stdout)))
        versions = sorted(set(re.findall(r'\b(?:GLIBCXX|GLIBC|CXXABI)_[0-9.]+', result.stdout)))
        interpreters = re.findall(r'Requesting program interpreter: ([^\]]+)', result.stdout)
        if 'libc.so.6' not in libraries or len(interpreters) != 1:
            raise ValueError('Incomplete ELF interpreter/dependency inspection')
        abi = {'versions': versions, 'interpreter': interpreters[0]}
    else:
        libraries = sorted(set(re.findall(r'^\s+Name: (\S+)', result.stdout, re.M)))
        if not libraries or any(not value.lower().endswith('.dll') for value in libraries):
            raise ValueError('Incomplete PE import inspection')
        redistributable = [value for value in libraries if re.fullmatch(
            r'(?:vcruntime|msvcp|concrt|vcomp)\d+[a-z0-9_]*\.dll', value, re.I)]
        if redistributable:
            names = ', '.join(redistributable)
            raise ValueError(f'Windows launcher imports versioned MSVC runtime DLLs ({names})')
        abi = {}
    return {'libraries': libraries, **abi, 'inspection_tool': Path(command).name,
            'inspection_tool_SHA256': digest(Path(command)), 'runtime_closure_qualified': False}


def native_gs_specification(root, name, *, default_native_gs=False):
    pins = tomllib.loads(package_member(root, 'third_party/pins.toml').read_text(encoding='utf-8'))
    source = next(pin for pin in pins['reference'] if pin['name'] == 'pcsx2-gs-metal-proof')
    recipe = json.loads(package_member(root, 'native/gs_wgpu/source.json').read_text(encoding='utf-8'))
    windows = name == 'windows-x86_64'
    resource_pin = pins['gs_direct3d12' if windows else 'gs_vulkan']
    if (recipe['pcsx2_commit'] != source['commit'] or recipe['archive_sha256'] != source['source_sha256'] or
            resource_pin['source_commit'] != source['commit'] or
            (windows and pins['gs_windows']['source_commit'] != source['commit'])):
        raise ValueError('Native GS source and resource revisions differ from the package pins')
    if windows:
        dependencies = [(pin['archive'], pin) for pin in
                        (*pins['gs_windows']['dependency'], *pins['sdl_windows']['dependency'])]
    else:
        dependencies = [(SHADERC_ARCHIVE, pins['gs_vulkan']['shaderc'])]
    files = {GS_ARCHIVE: source['source_sha256']}
    sizes = {GS_ARCHIVE: None}
    for member, pin in dependencies:
        if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_.-]*', member):
            raise ValueError('Invalid native GS dependency archive name')
        relative = f'{GS_DEPENDENCIES}/{member}'
        if relative in files:
            raise ValueError('Duplicate native GS dependency archive')
        files[relative] = pin['archive_sha256']
        sizes[relative] = pin['archive_bytes']
    return {'backend': TARGETS[name][1], 'experimental': True, 'default_backend_changed': default_native_gs,
            'version': source['version'], 'source_commit': source['commit'], 'source_url': source['source_url'],
            'license': source['license'], 'source_archive': GS_ARCHIVE,
            'dependency_archives': GS_DEPENDENCIES, 'files': files}, sizes


def check_gs_archive(path, name, expected, size):
    if (path.is_symlink() or not path.is_file() or
            not 0 < path.stat().st_size <= 32 * 1024 * 1024 or
            (size is not None and path.stat().st_size != size) or digest(path) != expected):
        raise ValueError(f'Native GS archive differs from its pin: {name}')


def native_gs_inputs(root, name, archive, dependencies, *, default_native_gs=False):
    specification, sizes = native_gs_specification(root, name, default_native_gs=default_native_gs)
    rows = []
    for member, checksum in specification['files'].items():
        path = archive if member == GS_ARCHIVE else package_member(dependencies, Path(member).name)
        check_gs_archive(path, member, checksum, sizes[member])
        rows.append((path, member, checksum, sizes[member]))
    return specification, rows


def copy_gs_inputs(output, rows):
    for source, relative, checksum, size in rows:
        destination = package_member(output, relative)
        if destination.exists():
            raise ValueError(f'Native GS archive collides with a packaged file: {relative}')
        copy_regular(source, destination)
        destination.chmod(0o644)
        check_gs_archive(destination, relative, checksum, size)


def verify(directory, *, installed=False):
    root = directory.resolve()
    metadata = json.loads(package_member(root, 'package.json').read_text(encoding='utf-8'))
    if metadata.get('platform') == 'macos-aarch64':
        from package_macos import verify as verify_macos
        return verify_macos(root, installed=installed)
    name = metadata.get('platform')
    if (metadata.get('schema') != 2 or name not in TARGETS or
            metadata.get('signing') != 'unsigned' or metadata.get('notarized') is not False):
        raise ValueError('Unsupported package identity')
    target, backend, binary = TARGETS[name]
    if (metadata.get('target') != target or metadata.get('native_gs_target') != backend or
            metadata.get('launcher') != binary or binary not in metadata['files']):
        raise ValueError('Package launcher/target identity differs')
    verify_inventory(root, metadata['files'], installed=installed, windows=name == 'windows-x86_64')
    verify_binary(package_member(root, binary), name)
    expected = metadata['files']
    bundled_archives = {member: item['sha256'] for member, item in expected.items()
                        if member.startswith(GS_INPUTS + '/')}
    gs_directory = package_member(root, GS_INPUTS, directory=True)
    if 'native_gs' in metadata or bundled_archives or gs_directory.exists():
        if not GS_PIN_INPUTS <= expected.keys():
            raise ValueError('Native GS package is missing its source pins')
        gs = metadata.get('native_gs')
        if not isinstance(gs, dict) or type(gs.get('default_backend_changed')) is not bool:
            raise ValueError('Native GS package identity differs from pinned archives')
        default = gs['default_backend_changed']
        specification, sizes = native_gs_specification(root, name, default_native_gs=default)
        if gs != specification or bundled_archives != specification['files']:
            raise ValueError('Native GS package identity differs from pinned archives')
        dependency_directory = package_member(root, GS_DEPENDENCIES, directory=True)
        shipped_dependencies = {Path(member).name for member in sizes if member != GS_ARCHIVE}
        if ({path.name for path in gs_directory.iterdir()} != {Path(GS_ARCHIVE).name, dependency_directory.name} or
                {path.name for path in dependency_directory.iterdir()} != shipped_dependencies):
            raise ValueError('Native GS package contains unexpected files in its source directory')
        for member, size in sizes.items():
            if size is not None and package_member(root, member).stat().st_size != size:
                raise ValueError(f'Native GS archive size differs from its pin: {member}')
    return metadata


def validate_output_paths(root):
    for relative in ('.work/m7-package', 'dist', '.cache/cargo', 'target'):
        private_path(root, relative)
    private_path(root, '.work/.task-created', directory=False)


def build(gs_source_archive=None, dependency_archives=None, *, default_native_gs=False):
    name = native_platform()
    if name == 'macos-aarch64':
        from package_macos import build as build_macos
        if dependency_archives is not None:
            raise ValueError('--dependency-archives applies to Linux and Windows packages')
        return build_macos(gs_source_archive, default_native_gs=default_native_gs)
    if (gs_source_archive is None) != (dependency_archives is None):
        raise ValueError('Native GS packages require both --gs-source-archive and --dependency-archives')
    if default_native_gs and gs_source_archive is None:
        raise ValueError('--default-native-gs requires bundled GS inputs')
    native = (native_gs_inputs(ROOT, name, gs_source_archive.absolute(), dependency_archives.absolute(),
                               default_native_gs=default_native_gs)
              if gs_source_archive is not None else None)
    target, backend, member = TARGETS[name]
    windows = name == 'windows-x86_64'
    validate_output_paths(ROOT)
    names, errors = check(ROOT)
    if errors:
        raise ValueError('\n'.join(errors))
    environment = dict(os.environ, CARGO_HOME=str(ROOT / '.cache/cargo'),
                       CARGO_TARGET_DIR=str(ROOT / 'target'), RUSTUP_AUTO_INSTALL='0')
    cargo = ['cargo.exe'] if windows else [str(ROOT / 'scripts/cargo.sh')]
    environment = release_cargo_environment(ROOT, target, cargo, env=environment)
    if windows:
        # The release CLI starts before the Windows C++ build tools are installed.
        environment['CARGO_ENCODED_RUSTFLAGS'] += '\x1f-Ctarget-feature=+crt-static'
    subprocess.run([*cargo, 'build', '--release', '--locked', '--target', target, '-p', 'ps2-reloaded'],
                   cwd=ROOT, env=environment, check=True, timeout=600)
    binary = ROOT / 'target' / target / 'release' / Path(member).name
    if binary.is_symlink() or not binary.is_file():
        raise ValueError('Native release launcher is absent or linked')
    verify_binary(binary, name)
    verify_launcher_checkout_path(binary, ROOT)
    dependencies = inspect_dependencies(binary, name)
    work = ROOT / '.work/m7-package' / str(time.time_ns())
    output = work / ('ps2-reloaded-' + name)
    output.mkdir(parents=True)
    with (ROOT / '.work/.task-created').open('a') as log:
        log.write(work.relative_to(ROOT).as_posix() + '\n')
    for source in names:
        copy_regular(ROOT / source, output / source)
    copy_regular(binary, output / member)
    if native:
        copy_gs_inputs(output, native[1])
    if not windows:
        wrapper = output / 'ps2-reloaded'
        wrapper.write_text('#!/bin/sh\nset -eu\nROOT="$(cd "$(dirname "$0")" && pwd)"\nexec "$ROOT/bin/ps2-reloaded" --project "$ROOT" "$@"\n')
        wrapper.chmod(0o755)
    # Cargo uses the exact same local cache as the release build, including on Windows.
    notices = rust_notices(ROOT, output, target, cargo, env=environment)
    commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True, encoding='utf-8').strip()
    dirty = bool(subprocess.check_output(['git', 'status', '--porcelain'], cwd=ROOT))
    metadata = {'schema': 2, 'platform': name, 'target': target, 'native_gs_target': backend,
                'launcher': member, 'source_commit': commit, 'source_worktree_dirty': dirty,
                'signing': 'unsigned', 'notarized': False, 'rust_notices': notices,
                'scope': 'Framework candidate. Requires installed native build tools and pinned open dependencies. No game, physical-device or clean-install certification.',
                'dependency_closure_qualified': False, 'binary_dependencies': dependencies,
                'files': file_inventory(output, windows=windows)}
    if native:
        metadata['native_gs'] = native[0]
    (output / 'package.json').write_text(json.dumps(metadata, indent=2, ensure_ascii=False) + '\n', encoding='utf-8')
    verify(output)
    (ROOT / 'dist').mkdir(exist_ok=True)
    suffix = '.zip' if windows else '.tar.gz'
    archive = ROOT / 'dist' / (output.name + '-' + work.name + suffix)
    if windows:
        with zipfile.ZipFile(archive, 'x', compression=zipfile.ZIP_DEFLATED) as bundle:
            for path in sorted(output.rglob('*')):
                if path.is_file():
                    bundle.write(path, arcname=(Path(output.name) / path.relative_to(output)).as_posix())
    else:
        with tarfile.open(archive, 'x:gz') as bundle:
            bundle.add(output, arcname=output.name, recursive=True)
    summary = {'directory': output.relative_to(ROOT).as_posix(),
               'archive': archive.relative_to(ROOT).as_posix(), 'sha256': digest(archive),
               'bytes': archive.stat().st_size, 'source_commit': commit,
               'source_worktree_dirty': dirty, 'platform': name, 'target': target,
               'signing': 'unsigned', 'files': len(metadata['files']), 'notarized': False,
               'native_gs_inputs': native is not None,
               'dependency_closure_qualified': False, 'game_compatibility_qualified': False}
    (work / 'result.json').write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(summary))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--verify', type=Path, help='Verify an untouched extracted candidate')
    mode.add_argument('--verify-installed', type=Path, help='Verify declared payload without traversing saves/caches')
    mode.add_argument('--gs-source-archive', type=Path, help='Package the pinned original GS source archive')
    parser.add_argument('--dependency-archives', type=Path,
                        help='Pinned Shaderc (Linux) or direct GS/SDL source archives (Windows)')
    parser.add_argument('--default-native-gs', action='store_true',
                        help='Build a candidate whose ordinary CLI selects the bundled native GS')
    args = parser.parse_args()
    if args.verify or args.verify_installed:
        if args.dependency_archives is not None or args.default_native_gs:
            parser.error('--dependency-archives and --default-native-gs apply only when building')
        metadata = verify(args.verify or args.verify_installed, installed=bool(args.verify_installed))
        print(json.dumps({'integrity_passed': True, 'platform': metadata['platform'],
                          'files': len(metadata['files']), 'signing': metadata['signing']}))
    else:
        build(args.gs_source_archive, args.dependency_archives, default_native_gs=args.default_native_gs)


if __name__ == '__main__':
    main()
