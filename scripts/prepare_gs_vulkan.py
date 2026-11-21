#!/usr/bin/env python3
"""Prepare the pinned original Shaderc source; installs no compiler or package."""
import argparse
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import tarfile
import tempfile
import tomllib
import urllib.request

from workspace_paths import private_path

ROOT = Path(__file__).resolve().parents[1]


def verify_source(root, pin):
    rows = {}
    total = 0
    for path in sorted(root.rglob('*')):
        if path.is_symlink():
            raise ValueError('Shaderc source must not contain links')
        if path.is_dir():
            continue
        if not path.is_file():
            raise ValueError('Shaderc source contains another file type')
        total += path.stat().st_size
        if total > pin['bytes'] or len(rows) >= pin['files']:
            raise ValueError('Shaderc source exceeds its pin')
        rows[path.relative_to(root).as_posix()] = hashlib.sha256(path.read_bytes()).hexdigest()
    digest = hashlib.sha256(''.join(k + '\0' + v + '\n' for k, v in sorted(rows.items())).encode()).hexdigest()
    if len(rows) != pin['files'] or total != pin['bytes'] or digest != pin['tree_sha256']:
        raise ValueError('Shaderc source inventory differs from its pin')


def extract_source(data, destination, pin):
    if len(data) != pin['archive_bytes'] or hashlib.sha256(data).hexdigest() != pin['archive_sha256']:
        raise ValueError('Shaderc archive differs from its pin')
    seen = set()
    total = 0
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:gz') as bundle:
        for member in bundle:
            name = PurePosixPath(member.name)
            if (name.is_absolute() or '..' in name.parts or not name.parts or
                    name.parts[0] != 'shaderc-' + pin['commit']):
                raise ValueError('Invalid Shaderc archive path')
            if member.isdir():
                continue
            if not member.isfile() or len(name.parts) < 2:
                raise ValueError('Shaderc archive must contain regular files')
            relative = PurePosixPath(*name.parts[1:]).as_posix()
            total += member.size
            if relative in seen or len(seen) >= pin['files'] or total > pin['bytes']:
                raise ValueError('Shaderc archive inventory exceeds its pin')
            seen.add(relative)
            target = private_path(destination, relative, directory=False)
            target.parent.mkdir(parents=True, exist_ok=True)
            with target.open('xb') as output:
                source = bundle.extractfile(member)
                remaining = member.size
                while remaining:
                    block = source.read(min(remaining, 65536))
                    if not block:
                        raise ValueError('Truncated Shaderc archive member')
                    output.write(block)
                    remaining -= len(block)
    verify_source(destination, pin)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    choice = parser.add_mutually_exclusive_group(required=True)
    choice.add_argument('--archive', type=Path, help='Existing matching source tar.gz')
    choice.add_argument('--download', action='store_true', help='Fetch only the pinned original source')
    args = parser.parse_args()
    pin = tomllib.loads((ROOT / 'third_party/pins.toml').read_text())['gs_vulkan']['shaderc']
    destination = private_path(ROOT, pin['source_dir'])
    reused = destination.exists()
    if reused:
        verify_source(destination, pin)
    else:
        if args.archive:
            if args.archive.stat().st_size != pin['archive_bytes']:
                raise ValueError('Shaderc archive size differs from its pin')
            data = args.archive.read_bytes()
        else:
            request = urllib.request.Request(pin['source_url'], headers={'User-Agent': 'ps2-reloaded-source'})
            with urllib.request.urlopen(request, timeout=30) as response:
                data = response.read(pin['archive_bytes'] + 1)
        destination.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix='shaderc-stage-', dir=destination.parent) as stage:
            source = Path(stage) / 'source'
            source.mkdir()
            extract_source(data, source, pin)
            source.rename(destination)
    print(json.dumps({'source': str(destination), 'source_commit': pin['commit'],
                      'tree_sha256': pin['tree_sha256'], 'reused': reused,
                      'tools_installed': False}, indent=2))


if __name__ == '__main__':
    main()
