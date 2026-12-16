"""Reserve and retire disposable host storage for local VM validation on macOS."""

import argparse
from contextlib import suppress
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import mkdtemp, NamedTemporaryFile
from zipfile import ZipFile

from package_common import digest


MIB = 1024**2
PREFIX = 'ps2-reloaded-validation.'


def allocated(path):
    size = subprocess.check_output(['/usr/bin/du', '-xsk', path], text=True, timeout=30)
    return int(size.split()[0]) * 1024


def check_space(path, budget, reserve, used):
    free = shutil.disk_usage(path).free
    if used > budget or free < reserve + budget - used:
        raise ValueError(f'Insufficient validation space ({free // MIB} MiB free, {used // MIB} MiB in use)')
    return free


def identity(path):
    if path.is_symlink() or not path.is_dir():
        raise ValueError(f'Invalid scratch directory: {path}')
    stat = path.stat()
    return [stat.st_dev, stat.st_ino]


def read_record(record, parent, trash):
    state = json.loads(record.read_text(encoding='utf-8'))
    path = Path(state['scratch'])
    target = trash / f'PS2-Reloaded-{path.name}'
    prefix = state['prefix']
    if (re.fullmatch(r'ps2-[a-z0-9-]+\.', prefix) is None or path.parent != parent or
            not path.name.startswith(prefix) or str(target) != state['trash']):
        raise ValueError('Scratch record does not match the validation paths')
    return state, path, target


def write_record(path, result):
    temporary = None
    try:
        with NamedTemporaryFile(mode='w', dir=path.parent, prefix=f'.{path.name}.',
                                encoding='utf-8', delete=False) as handle:
            temporary = Path(handle.name)
            json.dump(result, handle, indent=2)
            handle.write('\n')
            handle.flush()
            os.fsync(handle.fileno())
        os.link(temporary, path)
    finally:
        if temporary is not None:
            # A published receipt stays valid if this extra link cannot be removed.
            with suppress(OSError):
                temporary.unlink(missing_ok=True)


def reserve(record, parent, trash, budget, minimum_free, prefix=PREFIX):
    if budget <= 0 or minimum_free < 0:
        raise ValueError('The scratch budget must be positive and the reserve nonnegative')
    if re.fullmatch(r'ps2-[a-z0-9-]+\.', prefix) is None:
        raise ValueError('Use a project scratch prefix such as ps2-reloaded-validation.')
    if parent.stat().st_dev != trash.stat().st_dev:
        raise ValueError('Scratch and Trash must be on the same volume')
    if record.exists():
        state, path, _ = read_record(record, parent, trash)
        if (budget, minimum_free, prefix) != (state['budget_bytes'], state['reserve_bytes'], state['prefix']):
            raise ValueError('Use the original prefix, budget and reserve to resume validation')
        if state['identity'] != identity(path):
            raise ValueError('Scratch directory identity changed')
        check_space(path, budget, minimum_free, allocated(path))
        return state

    if not record.parent.is_dir() or record.parent.is_relative_to(parent):
        raise ValueError('Place the scratch record in the retained validation directory')
    free = check_space(parent, budget, minimum_free, 0)
    path = Path(mkdtemp(prefix=prefix, dir=parent))
    state = {'scratch': str(path), 'trash': str(trash / f'PS2-Reloaded-{path.name}'), 'prefix': prefix,
             'identity': identity(path), 'budget_bytes': budget, 'reserve_bytes': minimum_free,
             'available_before_bytes': free}
    try:
        write_record(record, state)
    except OSError:
        path.rmdir()
        raise
    return state


def retire(record, parent, trash, proof):
    state, path, target = read_record(record, parent, trash)
    proof = proof.resolve(strict=True)
    if proof.is_relative_to(path) or proof.is_relative_to(trash):
        raise ValueError('Keep the sealed proof outside scratch and Trash')
    proof_sha = digest(proof)
    with ZipFile(proof) as archive:
        if not archive.namelist() or archive.testzip() is not None:
            raise ValueError('The validation proof is empty or damaged')
    if proof_sha != digest(proof):
        raise ValueError('The validation proof changed during verification')
    receipt_path = record.with_suffix('.retired.json')
    if receipt_path.exists():
        retired = json.loads(receipt_path.read_text(encoding='utf-8'))
        if retired['proof_sha256'] != proof_sha or identity(target) != state['identity']:
            raise ValueError('Completed validation differs from the retirement record')
        return retired
    if path.exists():
        if identity(path) != state['identity'] or target.exists() or target.is_symlink():
            raise ValueError('Scratch identity or Trash destination changed')
        if path.stat().st_dev != trash.stat().st_dev:
            raise ValueError('Scratch and Trash must be on the same volume')
        if any(Path(directory).is_mount() for directory, _, _ in os.walk(path)):
            raise ValueError('Unmount the scratch volumes before retirement')
        size = allocated(path)
        handles = subprocess.run(['/usr/sbin/lsof', '-nP', '+D', path], capture_output=True, timeout=30)
        if handles.returncode != 1 or handles.stdout or handles.stderr:
            raise ValueError('Stop the validation VM and close scratch files before retirement')
        if identity(path) != state['identity'] or target.exists() or target.is_symlink():
            raise ValueError('Scratch changed before retirement')
        os.rename(path, target)
    else:
        if identity(target) != state['identity']:
            raise ValueError('Retired scratch identity changed')
        size = allocated(target)
    result = {**state, 'proof': str(proof), 'proof_sha256': proof_sha, 'allocated_bytes_moved': size,
              'available_after_bytes': shutil.disk_usage(trash).free}
    write_record(receipt_path, result)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    subcommands = parser.add_subparsers(dest='action', required=True)
    provision = subcommands.add_parser('reserve')
    provision.add_argument('record', type=Path)
    provision.add_argument('--budget-mib', type=int, required=True)
    provision.add_argument('--reserve-mib', type=int, required=True)
    provision.add_argument('--prefix', default=PREFIX)
    finish = subcommands.add_parser('retire')
    finish.add_argument('record', type=Path)
    finish.add_argument('proof', type=Path)
    args = parser.parse_args()
    if sys.platform != 'darwin':
        parser.error('The local VM scratch workflow uses the macOS Trash')
    parent, trash = Path('/private/tmp'), Path.home() / '.Trash'
    if args.action == 'reserve':
        state = reserve(args.record.resolve(), parent, trash, args.budget_mib * MIB, args.reserve_mib * MIB,
                        args.prefix)
        print(state['scratch'])
    else:
        print(json.dumps(retire(args.record.resolve(), parent, trash, args.proof)))


if __name__ == '__main__':
    main()
