#!/usr/bin/env python3
"""Verify and stage packaged CMake/Ninja; installed versions remain read-only."""
import argparse
import csv
import email
import hashlib
import json
from pathlib import Path
import re
import stat
import tempfile
import tomllib

from package_common import copy_regular, digest, package_member

ROOT = Path(__file__).resolve().parents[1]


def specification(root):
    spec = tomllib.loads(package_member(root, 'third_party/pins.toml').read_text())['macos_build_tools']
    package_member(root, spec['package_prefix'], directory=True)
    if (spec['format'] != 1 or not 0 < spec['file_count'] <= 10000 or
            not 0 < spec['byte_count'] <= 128 * 1024 * 1024 or
            not re.fullmatch('[0-9a-f]{64}', spec['tree_sha256']) or
            any(not re.fullmatch(r'\d+\.\d+\.\d+', spec[name + '_version']) for name in ('cmake', 'ninja'))):
        raise ValueError('Invalid macOS build-tool pins')
    return spec


def identity(rows):
    entries = [(name, digest(source), 0o755 if source.stat().st_mode & 0o111 else 0o644)
               for source, name in sorted(rows, key=lambda row: row[1])]
    return hashlib.sha256(json.dumps(entries, separators=(',', ':')).encode()).hexdigest()


def verify_rows(rows, spec):
    if (len(rows) != spec['file_count'] or len({name for _, name in rows}) != len(rows) or
            any(source.is_symlink() or not source.is_file() or source.stat().st_size > 64 * 1024 * 1024
                for source, _ in rows) or
            sum(source.stat().st_size for source, _ in rows) != spec['byte_count'] or
            identity(rows) != spec['tree_sha256']):
        raise ValueError('macOS build-tool inventory differs from its pin')


def installed_inputs(root, spec):
    sites = list((root / '.tools/python/lib').glob('python*/site-packages'))
    sites = [p for p in sites if (p / f"cmake-{spec['cmake_version']}.dist-info").is_dir()]
    if len(sites) != 1:
        raise ValueError('Expected one installed pinned CMake distribution')
    site = sites[0]
    rows = [(package_member(site, 'cmake/data/bin/cmake'), 'cmake/bin/cmake'),
            (package_member(root, '.tools/python/bin/ninja'), 'ninja/bin/ninja')]
    for name in ('cmake', 'ninja'):
        metadata = site / f"{name}-{spec[name + '_version']}.dist-info"
        message = email.message_from_string(package_member(site, str(metadata.relative_to(site) / 'METADATA')).read_text())
        if message['Name'] != name or message['Version'] != spec[name + '_version']:
            raise ValueError('Installed build-tool version differs from its pin')
        record = package_member(site, str(metadata.relative_to(site) / 'RECORD'))
        for relative, *_ in csv.reader(record.read_text().splitlines()):
            target = None
            license_prefix = metadata.name + '/licenses/'
            if relative.startswith(license_prefix):
                target = 'notices/' + name + '/' + relative.removeprefix(license_prefix)
            if name == 'cmake':
                version = '.'.join(spec['cmake_version'].split('.')[:2])
                if relative.startswith('cmake/data/share/cmake-' + version + '/'):
                    target = relative.removeprefix('cmake/data/')
                    target = 'cmake/' + target
                elif (relative.startswith('cmake/data/doc/cmake/') and
                      not relative.endswith('/CMake.qch')):
                    target = 'cmake/' + relative.removeprefix('cmake/data/')
            if target:
                source = package_member(site, relative)
                package_member(root, spec['package_prefix'] + '/' + target)
                rows.append((source, target))
    return rows


def _required(root):
    path = package_member(root, 'package.json')
    return path.exists() and bool({'macos_build_tools', 'native_gs'} & json.loads(path.read_text()).keys())


def packaged_inputs(root, spec, *, required=False):
    prefix = package_member(root, spec['package_prefix'], directory=True)
    if not prefix.exists():
        if required or _required(root):
            raise ValueError('Required packaged macOS build tools are missing')
        return None
    rows = []
    for path in prefix.rglob('*'):
        if path.is_symlink() or not (path.is_file() or path.is_dir()):
            raise ValueError('Packaged build-tool input contains a link or special file')
        if path.is_file():
            if len(rows) >= spec['file_count']:
                raise ValueError('Packaged build tools contain unexpected files')
            relative = path.relative_to(prefix).as_posix()
            package_member(prefix, relative)
            rows.append((path, relative))
    verify_rows(rows, spec)
    if _required(root):
        value = json.loads(package_member(root, 'package.json').read_text())
        if value.get('macos_build_tools') != spec:
            raise ValueError('Packaged macOS build-tool metadata differs from its pin')
    return rows


def metadata(root):
    return specification(root)


def package_inputs(root, *, require_packaged=False):
    spec = specification(root)
    rows = packaged_inputs(root, spec, required=require_packaged)
    if rows is None:
        rows = installed_inputs(root, spec)
        verify_rows(rows, spec)
    return spec, [(source, spec['package_prefix'] + '/' + name, digest(source)) for source, name in rows]


def _put(root, source, relative):
    target = package_member(root, relative)
    mode = 0o755 if source.stat().st_mode & 0o111 else 0o644
    checksum = digest(source)
    if (target.exists() and target.stat().st_nlink == 1 and digest(target) == checksum and
            stat.S_IMODE(target.stat().st_mode) == mode):
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(prefix='.tool-stage-', dir=target.parent, delete=False) as pending:
        temporary = Path(pending.name)
    try:
        copy_regular(source, temporary)
        if digest(temporary) != checksum:
            raise ValueError('Build tool changed during staging')
        temporary.replace(target)
    finally:
        temporary.unlink(missing_ok=True)


def stage(root):
    spec = specification(root)
    rows = packaged_inputs(root, spec)
    if rows is None:
        return False
    candidates = list((root / '.tools/python/lib').glob('python*/site-packages/cmake/data'))
    if len(candidates) > 1:
        raise ValueError('Ambiguous local CMake data directories')
    data = (candidates[0] if candidates else root / '.tools/python/lib/python3/site-packages/cmake/data')
    data_name = data.relative_to(root).as_posix()
    for source, name in rows:
        if name.startswith('cmake/'):
            relative = data_name + '/' + name.removeprefix('cmake/')
        elif name == 'ninja/bin/ninja':
            relative = '.tools/python/bin/ninja'
        else:
            relative = '.tools/python/' + name
        _put(root, source, relative)
    # No interpreter or absolute installation path is embedded in this wrapper.
    wrapper = """#!/bin/sh
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CMAKE=
for candidate in "$ROOT"/lib/python*/site-packages/cmake/data/bin/cmake; do
    [ -f "$candidate" ] || continue
    [ -z "$CMAKE" ] || { echo 'Ambiguous local CMake data' >&2; exit 1; }
    CMAKE="$candidate"
done
[ -n "$CMAKE" ] || { echo 'Missing local CMake data' >&2; exit 1; }
exec "$CMAKE" "$@"
"""
    with tempfile.TemporaryDirectory(prefix='tool-wrapper-', dir=root / '.tools/python') as scratch:
        source = Path(scratch) / 'cmake'
        source.write_text(wrapper)
        source.chmod(0o755)
        _put(root, source, '.tools/python/bin/cmake')
    packaged_inputs(root, spec, required=True)
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--versions', action='store_true')
    args = parser.parse_args()
    if args.versions:
        spec = specification(ROOT)
        print(spec['cmake_version'], spec['ninja_version'])
    elif stage(ROOT):
        print('Pinned packaged CMake and Ninja staged locally.')


if __name__ == '__main__':
    main()
