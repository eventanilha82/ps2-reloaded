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
    adapted = {}
    for item in [{'path': 'CMakeLists.txt', **patch}, *patch.get('files', [])]:
        original = (source / item['path']).read_text()
        if hashlib.sha256(original.encode()).hexdigest() != item['before_sha256']:
            raise ValueError('SDL2 CMake preimage differs; re-audit ' + item['path'])
        result = original
        for edit in item.get('edits', [item]):
            if result.count(edit['before']) != 1:
                raise ValueError('SDL2 CMake edit must have a unique preimage: ' + item['path'])
            result = result.replace(edit['before'], edit['after'], 1)
        if hashlib.sha256(result.encode()).hexdigest() != item['after_sha256']:
            raise ValueError('SDL2 CMake result differs from the audited adaptation: ' + item['path'])
        adapted[item['path']] = result
    output = private_path(ROOT, '.work/sdl2-source')

    def stage_directory(directory, destination):
        destination.mkdir(parents=True, exist_ok=True)
        for entry in directory.iterdir():
            if entry.name == '.git':
                continue
            relative = entry.relative_to(source).as_posix()
            if relative in adapted:
                continue
            target = destination / entry.name
            branch = any(name.startswith(relative + '/') for name in adapted)
            if target.is_symlink():
                if target.resolve() != entry.resolve():
                    raise ValueError('Unexpected SDL2 source link')
                if branch:
                    # Migrate only our old expected directory link; never its target.
                    target.unlink()
            elif target.exists() and not (branch and target.is_dir()):
                raise ValueError('SDL2 stage contains an unexpected source entry')
            if branch:
                stage_directory(entry, private_path(ROOT, target.relative_to(ROOT)))
            elif not target.is_symlink():
                target.symlink_to(entry, target_is_directory=entry.is_dir())

    stage_directory(source, output)
    for name, result in adapted.items():
        target = private_path(ROOT, (output / name).relative_to(ROOT), directory=False)
        with tempfile.NamedTemporaryFile(mode='w', dir=target.parent, prefix='.CMake-',
                                         delete=False) as stream:
            temporary = Path(stream.name)
            stream.write(result)
        try:
            temporary.replace(target)
        finally:
            temporary.unlink(missing_ok=True)
    with (ROOT / '.work/.task-created').open('a') as log:
        log.write('.work/sdl2-source\n.work/sdl2-native\n')
    print('Pinned SDL2 source staged; header-copy and Wayland arguments use VERBATIM')


if __name__ == '__main__':
    main()
