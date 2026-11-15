#!/usr/bin/env python3
"""Stage the pinned SDL2 CMake adaptation without editing its checkout."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile
import sys
import tomllib

sys.dont_write_bytecode = True
from fetch_upstreams import verify_tracked_sources
from workspace_paths import private_path

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-root', action='store_true')
    parser.add_argument('--audit', action='store_true', help=argparse.SUPPRESS)
    args = parser.parse_args()
    for name in ['.cache', '.tools', '.work', '.tools/python', '.tools/native',
                 '.tools/wgpu-native', '.work/sdl2-source', '.work/sdl2-native',
                 'third_party', 'third_party/SDL2', 'third_party/ps2-web-recomp',
                 'third_party/rea-launcher-sdk', '.work/native-tools', '.work/tool-signing']:
        private_path(ROOT, name)
    private_path(ROOT, '.work/.task-created', directory=False)
    if args.check_root:
        return
    pins = tomllib.loads((ROOT / 'third_party/pins.toml').read_text())
    pin = next(p for p in pins['repository'] if p['name'] == 'SDL2')
    source = ROOT / 'third_party/SDL2'
    revision = subprocess.check_output(['git', '-C', str(source), 'rev-parse', 'HEAD'],
                                       text=True, timeout=15).strip()
    if revision != pin['commit']:
        raise ValueError('SDL2 revision differs from pins.toml')
    if args.audit:
        verify_tracked_sources(source)
        return
    subprocess.run([sys.executable, str(Path(__file__).resolve()), '--audit'],
                   check=True, timeout=120)
    patch = tomllib.loads((ROOT / 'patches/SDL2-native.toml').read_text())
    original = (source / 'CMakeLists.txt').read_text()
    if hashlib.sha256(original.encode()).hexdigest() != patch['before_sha256']:
        raise ValueError('SDL2 CMake preimage differs; re-audit the pin')
    if original.count(patch['before']) != 1:
        raise ValueError('SDL2 CMake edit must have a unique preimage')
    result = original.replace(patch['before'], patch['after'], 1)
    if hashlib.sha256(result.encode()).hexdigest() != patch['after_sha256']:
        raise ValueError('SDL2 CMake result differs from the audited adaptation')
    output = private_path(ROOT, '.work/sdl2-source')
    output.mkdir(parents=True, exist_ok=True)
    for entry in source.iterdir():
        if entry.name in ['.git', 'CMakeLists.txt']:
            continue
        target = output / entry.name
        if target.is_symlink():
            if target.resolve() != entry.resolve():
                raise ValueError('Unexpected SDL2 source link')
        elif target.exists():
            raise ValueError('SDL2 stage contains an unexpected source entry')
        else:
            target.symlink_to(entry, target_is_directory=entry.is_dir())
    target = output / 'CMakeLists.txt'
    with tempfile.NamedTemporaryFile(mode='w', dir=output, prefix='.CMakeLists-',
                                     delete=False) as stream:
        temporary = Path(stream.name)
        stream.write(result)
    try:
        temporary.replace(target)
    finally:
        temporary.unlink(missing_ok=True)
    with (ROOT / '.work/.task-created').open('a') as log:
        log.write('.work/sdl2-source\n.work/sdl2-native\n')
    print('Pinned SDL2 source staged; header-copy arguments use VERBATIM')


if __name__ == '__main__':
    main()
