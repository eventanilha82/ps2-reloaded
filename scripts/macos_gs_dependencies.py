"""Pinned GS development inputs; copied bytes, without installing packages."""
import json
from pathlib import Path
import tomllib

from package_common import digest, package_member

HEADER_INDEX = 'native/gs_wgpu/dependencies/macos/headers.json'


def specification(root):
    pins = tomllib.loads(package_member(root, 'third_party/pins.toml').read_text())['gs_macos_runtime']
    spec = json.loads(package_member(root, HEADER_INDEX).read_text())
    if (spec['format'] != 1 or set(spec['packages']) != set(pins['packages'])):
        raise ValueError('Invalid macOS GS development inventory')
    package_member(root, spec['prefix'], directory=True)
    rows = {}
    for name, pin in pins['packages'].items():
        package = spec['packages'][name]
        if package['version'] != pin['version'] or not package['headers']:
            raise ValueError('macOS GS headers and library versions differ')
        files = {f'include/{path}': checksum for path, checksum in package['headers'].items()}
        files.update({f'lib/{path}': checksum for path, checksum in pin['libraries'].items()})
        files.update({f'notices/{name}/{path}': checksum for path, checksum in pin['notices'].items()})
        for path, checksum in files.items():
            package_member(root, f"{spec['prefix']}/{path}")
            if path in rows or len(checksum) != 64 or any(c not in '0123456789abcdef' for c in checksum):
                raise ValueError('Duplicate or invalid macOS GS development input')
            rows[path] = (name, checksum)
    if not 0 < len(rows) <= 256:
        raise ValueError('Excessive macOS GS development inventory')
    return spec, pins, rows


def inputs(root, *, require_packaged=False):
    spec, pins, expected = specification(root)
    prefix = package_member(root, spec['prefix'], directory=True)
    packaged = prefix.exists()
    metadata = package_member(root, 'package.json')
    if metadata.exists():
        declared = json.loads(metadata.read_text()).get('native_gs', {}).get(
            'build_headers_libraries_bundled') is True
        require_packaged = require_packaged or declared
    if require_packaged and not packaged:
        raise ValueError('Missing packaged macOS GS dependencies')
    if packaged:
        actual = set()
        for path in prefix.rglob('*'):
            if path.is_symlink() or not (path.is_dir() or path.is_file()):
                raise ValueError('macOS GS dependency must be a regular file or directory')
            if path.is_file():
                actual.add(path.relative_to(prefix).as_posix())
        if actual != set(expected):
            raise ValueError('Packaged macOS GS dependency inventory differs')
    rows = []
    for relative, (name, checksum) in sorted(expected.items()):
        if packaged:
            source = package_member(prefix, relative)
        else:
            installed = Path(pins['packages'][name]['prefix']).resolve(strict=True)
            original = relative.removeprefix(f'notices/{name}/')
            source = (installed / original).resolve(strict=True)
            if not source.is_relative_to(installed):
                raise ValueError('Installed macOS GS input escapes its pinned prefix')
        if (not source.is_file() or not 0 < source.stat().st_size <= 64 * 1024 * 1024 or
                digest(source) != checksum):
            raise ValueError(f'macOS GS dependency differs from its pin: {relative}')
        rows.append((source, f"{spec['prefix']}/{relative}", checksum))
    return spec, rows
