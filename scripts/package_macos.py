#!/usr/bin/env python3
"""Build a local macOS ARM64 framework candidate, without game/build state."""
import argparse
import json
from pathlib import Path
import platform
import subprocess
import sys
import zipfile
import time
import tomllib

sys.dont_write_bytecode = True
from repo_check import check
import macos_gs_dependencies
import stage_macos_tools
from workspace_paths import private_path
from package_common import (copy_regular, digest, file_inventory, package_member,
                            release_cargo_environment, rust_notices, verify_inventory,
                            verify_launcher_checkout_path)

ROOT = Path(__file__).resolve().parents[1]


def verify(directory, *, installed=False):
    root = directory.resolve()
    metadata = json.loads(package_member(root, 'package.json').read_text())
    if (metadata.get('schema') != 1 or metadata['platform'] != 'macos-aarch64' or
            metadata['signing'] != 'ad-hoc-local' or metadata['notarized'] is not False):
        raise ValueError('Unsupported package identity')
    expected = metadata['files']
    verify_inventory(root, expected, installed=installed)
    if 'native_gs' in metadata:
        if not {'third_party/pins.toml', 'native/gs_wgpu/source.json'} <= expected.keys():
            raise ValueError('Native GS package is missing its source inventory')
        gs = metadata['native_gs']
        if not isinstance(gs, dict):
            raise ValueError('Native GS package identity differs from pinned inputs')
        bundled = gs.get('build_headers_libraries_bundled', False)
        default = gs.get('default_backend_changed')
        if type(default) is not bool or (default and bundled is not True):
            raise ValueError('Native GS default requires bundled build headers and libraries')
        native = native_gs_metadata(root, bundled=bundled, default_native_gs=default)
        if bundled:
            macos_gs_dependencies.inputs(root, require_packaged=True)
        if gs != native or any(
                expected.get(name, {}).get('sha256') != checksum
                for name, checksum in native['files'].items()):
            raise ValueError('Native GS package identity differs from pinned inputs')
    if 'macos_build_tools' in metadata and 'third_party/pins.toml' not in expected:
        raise ValueError('Packaged macOS build tools are missing their pinned inventory')
    pins = (tomllib.loads(package_member(root, 'third_party/pins.toml').read_text())
            if {'native_gs', 'macos_build_tools'} & metadata.keys() else {})
    tools_required = ('macos_build_tools' in metadata or
                      ('native_gs' in metadata and 'macos_build_tools' in pins))
    if tools_required:
        spec = stage_macos_tools.metadata(root)
        if metadata.get('macos_build_tools') != spec:
            raise ValueError('Packaged macOS build-tool metadata differs from its pin')
        rows = stage_macos_tools.packaged_inputs(root, spec, required=True)
        for source, relative in rows:
            name = spec['package_prefix'] + '/' + relative
            if expected.get(name, {}).get('sha256') != digest(source):
                raise ValueError('Packaged macOS build tool is missing from the inventory')
    return metadata


def native_gs_metadata(root, *, bundled=False, default_native_gs=False):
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
    if bundled:
        spec, _, dependencies = macos_gs_dependencies.specification(root)
        files.update({f"{spec['prefix']}/{name}": checksum
                      for name, (_, checksum) in dependencies.items()})
    return {'backend': 'metal', 'experimental': True, 'version': source['version'],
            'source_commit': source['commit'], 'source_url': source['source_url'],
            'license': source['license'], 'source_archive': archive,
            'metal_resource_directory': str(directory), 'files': files,
            'build_headers_libraries_bundled': bundled, 'default_backend_changed': default_native_gs}


def native_gs_inputs(root, archive, *, dependencies=False, default_native_gs=False):
    metadata = native_gs_metadata(root, bundled=dependencies, default_native_gs=default_native_gs)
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
    if dependencies:
        _, dependency_rows = macos_gs_dependencies.inputs(root)
        rows.extend(dependency_rows)
    return metadata, rows


def copy_native_gs_inputs(rows, output):
    for source, name, expected in rows:
        destination = output / name
        if destination.exists() or destination.is_symlink():
            raise ValueError(f'Native GS package member already exists: {name}')
        copy_regular(source, destination)
        if digest(source) != expected or digest(destination) != expected:
            raise ValueError(f'Native GS input changed during packaging: {name}')


def inputs_from_package(root, source, *, default_native_gs=False):
    """Reuse verified payloads under the producer's current pins."""
    source = source.resolve()
    metadata = verify(source, installed=True)
    prior = metadata.get('native_gs', {})
    native = native_gs_metadata(root, bundled=True, default_native_gs=default_native_gs)
    if prior != dict(native, default_backend_changed=prior.get('default_backend_changed')):
        raise ValueError('Input package GS sources and dependencies differ from current pins')
    if metadata.get('macos_build_tools') != stage_macos_tools.metadata(root):
        raise ValueError('Input package build tools differ from current pins')
    tools = stage_macos_tools.package_inputs(source, require_packaged=True)
    rows = [(package_member(source, name), name, checksum) for name, checksum in native['files'].items()]
    return (native, rows), tools


def validate_output_paths(root):
    for relative in ['.work/m7-package', 'dist', '.cache/cargo', 'target']:
        private_path(root, relative)
    private_path(root, '.work/.task-created', directory=False)


def build(gs_source_archive=None, *, gs_input_package=None, default_native_gs=False):
    if sys.platform != 'darwin' or platform.machine() != 'arm64':
        raise ValueError('This package requires an actual macOS ARM64 host')
    validate_output_paths(ROOT)
    if gs_input_package:
        if gs_source_archive:
            raise ValueError('Choose one source of macOS GS inputs')
        native, tools = inputs_from_package(ROOT, gs_input_package, default_native_gs=default_native_gs)
    elif gs_source_archive:
        native = native_gs_inputs(ROOT, gs_source_archive, dependencies=True, default_native_gs=default_native_gs)
        tools = stage_macos_tools.package_inputs(ROOT)
    else:
        if default_native_gs:
            raise ValueError('--default-native-gs requires bundled GS inputs')
        native, tools = None, None
    names, errors = check(ROOT)
    if errors:
        raise ValueError('\n'.join(errors))
    target = 'aarch64-apple-darwin'
    cargo = [str(ROOT / 'scripts/cargo.sh')]
    environment = release_cargo_environment(ROOT, target, cargo)
    subprocess.run([*cargo, 'build', '--release', '--locked', '--target', target, '-p', 'ps2-reloaded'],
                   cwd=ROOT, env=environment, check=True, timeout=600)
    binary = ROOT / 'target' / target / 'release/ps2-reloaded'
    if subprocess.check_output(['/usr/bin/lipo', '-archs', str(binary)], text=True, encoding='utf-8').strip() != 'arm64':
        raise ValueError('Build the ARM64 release launcher first')
    verify_launcher_checkout_path(binary, ROOT)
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
    if tools:
        copy_native_gs_inputs(tools[1], output)
    copy_regular(binary, output / 'bin/ps2-reloaded')
    subprocess.run(['/usr/bin/codesign', '--force', '--sign', '-', str(output / 'bin/ps2-reloaded')],
                   check=True, timeout=30)
    subprocess.run(['/usr/bin/codesign', '--verify', '--strict', str(output / 'bin/ps2-reloaded')],
                   check=True, timeout=30)
    wrapper = output / 'ps2-reloaded'
    wrapper.write_text('#!/bin/sh\nset -eu\nROOT="$(cd "$(dirname "$0")" && pwd)"\nexec "$ROOT/bin/ps2-reloaded" --project "$ROOT" "$@"\n')
    wrapper.chmod(0o755)
    notices = rust_notices(ROOT, output, target, cargo, env=environment)
    commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True, encoding='utf-8').strip()
    dirty = bool(subprocess.check_output(['git', 'status', '--porcelain'], cwd=ROOT))
    files = file_inventory(output)
    metadata = {'schema': 1, 'platform': 'macos-aarch64', 'source_commit': commit,
                'source_worktree_dirty': dirty, 'signing': 'ad-hoc-local', 'notarized': False,
                'scope': 'Framework candidate. Requires installed compiler/build tools and the player own inputs. Native GS packages include pinned development headers/libraries and CMake/Ninja. No game compatibility certification.',
                'rust_notices': notices, 'files': files}
    if native:
        metadata['native_gs'] = native[0]
    if tools:
        metadata['macos_build_tools'] = tools[0]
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
               'native_gs_inputs': native is not None, 'platform': 'macos-aarch64',
               'target': target}
    (work / 'result.json').write_text(json.dumps(summary, indent=2) + '\n')
    print(json.dumps(summary))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--verify', type=Path, help='Verify an untouched extracted candidate')
    mode.add_argument('--verify-installed', type=Path,
                      help='Verify installed payload without scanning build/save data')
    mode.add_argument('--gs-source-archive', type=Path,
                      help='Include pinned GS sources, Metal shaders, development headers and runtime libraries')
    mode.add_argument('--gs-input-package', type=Path,
                      help='Use pinned GS and build tool inputs from an extracted Metal package')
    parser.add_argument('--default-native-gs', action='store_true',
                        help='Build a candidate whose ordinary CLI selects the bundled native GS')
    args = parser.parse_args()
    if args.verify or args.verify_installed:
        if args.default_native_gs:
            parser.error('--default-native-gs applies only when building')
        metadata = verify(args.verify or args.verify_installed, installed=bool(args.verify_installed))
        scope = 'Installed payload' if args.verify_installed else 'Package'
        print(f'{scope} integrity passed: {len(metadata["files"])} files; {metadata["signing"]}; notarized=false')
    else:
        build(args.gs_source_archive, gs_input_package=args.gs_input_package,
              default_native_gs=args.default_native_gs)


if __name__ == '__main__':
    main()
