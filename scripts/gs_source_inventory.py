"""Derive the expected GS tree identity from the original source and patch pins."""
import argparse
import hashlib
import json
from pathlib import Path
import tomllib

from package_common import file_inventory


def tree_hash(rows):
    inventory = ''.join(f'{name}\0{rows[name]}\n' for name in sorted(rows))
    return hashlib.sha256(inventory.encode('utf-8')).hexdigest()


def expected_inventory(source, recipe, patches):
    original = {name: entry['sha256'] for name, entry in file_inventory(source).items()}
    if len(original) != recipe['files'] or tree_hash(original) != recipe['tree_sha256']:
        raise ValueError('Original GS tree differs from its recipe')

    overrides = {}
    for path in sorted(patches.glob('pcsx2-gs-*.toml')):
        with path.open('rb') as manifest:
            files = tomllib.load(manifest)['files']
        for patch in files:
            name = patch['path']
            if name in overrides or patch.get('output') is not None or original.get(name) != patch['before_sha256']:
                raise ValueError(f'Invalid pinned GS replacement: {path.name}: {name}')
            overrides[name] = patch['after_sha256']
    return {'active_source_overrides': len(overrides), 'active_tree_sha256': tree_hash(original | overrides)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, help='Verified original PCSX2 source directory')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    recipe = json.loads((root / 'native/gs_wgpu/source.json').read_bytes())
    print(json.dumps(expected_inventory(args.source, recipe, root / 'patches')))


if __name__ == '__main__':
    main()
