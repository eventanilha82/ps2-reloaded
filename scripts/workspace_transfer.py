#!/usr/bin/env python3
"""Record and verify a workspace transfer; never move files or rewrite receipts."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import stat
import subprocess

ROOT = Path(__file__).resolve().parents[1]
RECORD = Path('.work/workspace-transfer.json')
COLD = 0x40000000


def git(root, *args):
    return subprocess.run(['git', '-C', str(root), *args], check=True,
                          capture_output=True, text=True).stdout.strip()


def private_path(root, name):
    p = Path(name)
    if p.is_absolute() or '..' in p.parts or not p.parts:
        raise ValueError('Inventory path must stay within the project')
    parent = root
    for part in p.parts[:-1]:
        parent /= part
        if parent.is_symlink():
            raise ValueError('Inventory cannot traverse a linked directory')
    return root / p


def fingerprint(root, name, content=False):
    p = private_path(root, name)
    s = p.lstat()
    item = {'path': name, 'bytes': s.st_size, 'mode': stat.S_IMODE(s.st_mode)}
    if stat.S_ISLNK(s.st_mode):
        item['link'] = os.readlink(p)
    elif not stat.S_ISREG(s.st_mode):
        raise ValueError(f'Not a regular file or link: {name}')
    elif getattr(s, 'st_flags', 0) & COLD:
        item['cloud_only'] = True
    elif content:
        h = hashlib.sha256()
        with p.open('rb') as source:
            remaining = s.st_size
            while remaining:
                block = source.read(min(remaining, 1024 * 1024))
                if not block:
                    raise ValueError(f'Short read: {name}')
                h.update(block)
                remaining -= len(block)
        after = p.lstat()
        if (s.st_ino, s.st_size, s.st_mtime_ns) != (after.st_ino, after.st_size, after.st_mtime_ns):
            raise ValueError(f'File changed during inventory: {name}')
        item['sha256'] = h.hexdigest()
    return item


def verify_entries(root, entries):
    errors, cloud = [], []
    for expected in entries:
        name = expected['path']
        try:
            actual = fingerprint(root, name, 'sha256' in expected)
            for key in ('bytes', 'mode', 'link'):
                if actual.get(key) != expected.get(key):
                    raise ValueError(f'{key} changed')
            if actual.get('cloud_only'):
                cloud.append(name)
            elif 'sha256' in expected and actual.get('sha256') != expected['sha256']:
                raise ValueError('SHA-256 changed')
        except (OSError, ValueError) as error:
            errors.append(f'{name}: {error}')
    return errors, cloud


def snapshot(root):
    if git(root, 'status', '--porcelain'):
        raise ValueError('Commit or preserve authored changes before recording the transfer')
    selected = {n: True for n in git(root, 'ls-files', '-z').split('\0') if n}
    cleanup = root / '.work/cleanup-2026-11-18.json'
    if cleanup.exists():
        data = json.loads(cleanup.read_text())
        for row in data['retained_files']:
            selected.setdefault(row[0], False)
        for item in data['critical_artifacts']:
            selected[item['path']] = True
    migration = root / '.work/migration-2026-11-18.json'
    if migration.exists():
        for item in json.loads(migration.read_text())['restorations']:
            selected[item['path']] = True
    # Installed dependencies must travel too; metadata does not force hydration.
    for folder in ('.tools', '.cache', 'third_party'):
        for base, dirs, files in os.walk(root / folder, followlinks=False):
            for name in list(dirs):
                p = Path(base) / name
                if p.is_symlink():
                    dirs.remove(name)
                    selected.setdefault(str(p.relative_to(root)), False)
            for name in files:
                selected.setdefault(str((Path(base) / name).relative_to(root)), False)
    entries = [fingerprint(root, name, content) for name, content in sorted(selected.items())
               if Path(name).name != '.DS_Store']
    return {'format': 1, 'source': str(root), 'commit': git(root, 'rev-parse', 'HEAD'),
            'scope': 'Content hashes for authored/critical files; metadata for other retained private files and dependencies. Cloud placeholders are not downloaded or certified.',
            'entries': entries}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['snapshot', 'verify'])
    args = parser.parse_args()
    record = private_path(ROOT, str(RECORD))
    if args.action == 'snapshot':
        if record.exists():
            raise ValueError('Transfer record already exists; retain it and review before replacing')
        data = snapshot(ROOT)
        with record.open('x') as output:
            os.chmod(record, 0o600)
            json.dump(data, output, ensure_ascii=False, separators=(',', ':'))
            output.write('\n')
        errors, cloud = [], [x['path'] for x in data['entries'] if x.get('cloud_only')]
    else:
        data = json.loads(record.read_text())
        if data.get('format') != 1:
            raise ValueError('Unsupported transfer record')
        errors, cloud = verify_entries(ROOT, data['entries'])
        if git(ROOT, 'rev-parse', 'HEAD') != data['commit']:
            errors.append('Git HEAD differs from the recorded commit')
        if git(ROOT, 'status', '--porcelain'):
            errors.append('Authored working tree is no longer clean')
    print(json.dumps({'action': args.action, 'files': len(data['entries']),
                      'content_hashes': sum('sha256' in x for x in data['entries']),
                      'cloud_placeholders_unverified': len(cloud), 'errors': errors,
                      'receipts_and_build_caches_rebased': False}, ensure_ascii=False))
    return 1 if errors else 2 if cloud else 0


if __name__ == '__main__':
    raise SystemExit(main())
