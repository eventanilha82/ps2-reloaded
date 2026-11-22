"""Retain an opaque native candidate and its source-bound producer receipt."""
import argparse
import json
from pathlib import Path
import re
import shutil
import sys
import time

from package_common import copy_regular, digest, package_member

RECEIPT = 'candidate-receipt.json'
PLATFORMS = {'macos-aarch64': '.zip', 'linux-x86_64': '.tar.gz', 'windows-x86_64': '.zip'}


def regular(path):
    if path.is_symlink() or not path.is_file() or path.stat().st_nlink != 1:
        raise ValueError('Candidate inputs must be regular files without aliases')
    return path


def identity(receipt):
    if (not isinstance(receipt, dict) or not isinstance(receipt.get('candidate'), dict) or
            not isinstance(receipt.get('qualification'), dict)):
        raise ValueError('Candidate receipt has an invalid shape')
    platform = receipt.get('platform')
    candidate = receipt.get('candidate', {})
    proof = receipt.get('qualification', {})
    source = receipt.get('source_commit')
    name = candidate.get('file', '')
    if (receipt.get('format') != 1 or not isinstance(platform, str) or platform not in PLATFORMS or
            not isinstance(source, str) or not re.fullmatch('[0-9a-f]{40}', source) or
            not isinstance(name, str) or not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]*', name) or
            not name.endswith(PLATFORMS[platform]) or name == RECEIPT or
            not isinstance(candidate.get('SHA256'), str) or
            not re.fullmatch('[0-9a-f]{64}', candidate['SHA256']) or
            type(candidate.get('bytes')) is not int or candidate['bytes'] <= 0 or
            proof.get('passed') is not True or proof.get('source_worktree_dirty') is not False or
            proof.get('source_commit') != source or proof.get('platform') != platform or
            proof.get('archive_SHA256') != candidate['SHA256']):
        raise ValueError('Candidate identity or clean-source qualification differs')
    return candidate


def verify(directory):
    """Check transport integrity only; native inventory/execution is a separate gate."""
    root = Path(directory).resolve(strict=True)
    record = regular(package_member(root, RECEIPT))
    if record.stat().st_size > 4 * 1024 * 1024:
        raise ValueError('Candidate receipt exceeds its bound')
    receipt = json.loads(record.read_text(encoding='utf-8'))
    candidate = identity(receipt)
    if {path.name for path in root.iterdir()} != {RECEIPT, candidate['file']}:
        raise ValueError('Candidate directory has missing or unexpected entries')
    archive = regular(package_member(root, candidate['file']))
    if archive.stat().st_size != candidate['bytes'] or digest(archive) != candidate['SHA256']:
        raise ValueError('Candidate archive integrity differs')
    return receipt


def retain(root, built, qualification):
    """Copy exactly two files into a fresh nonhidden dist/ci namespace."""
    root = Path(root).resolve(strict=True)
    source = regular(package_member(root, built['archive']))
    if not source.is_relative_to(root / 'dist'):
        raise ValueError('Candidate archive must belong to dist')
    receipt = {'format': 1, 'platform': built['platform'], 'source_commit': built['source_commit'],
               'candidate': {'file': source.name, 'bytes': built['bytes'], 'SHA256': built['sha256']},
               'qualification': qualification}
    identity(receipt)
    before = digest(source), source.stat().st_size, source.stat().st_mtime_ns
    if before[:2] != (built['sha256'], built['bytes']) or built['source_worktree_dirty'] is not False:
        raise ValueError('Candidate archive or source changed before retention')
    relative = Path('dist/ci') / built['platform'] / (built['source_commit'] + '-' + str(time.time_ns()))
    output = package_member(root, (relative / RECEIPT).as_posix()).parent
    output.mkdir(parents=True, exist_ok=False)
    try:
        copy_regular(source, output / source.name)
        (output / RECEIPT).write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
        verify(output)
        if before != (digest(source), source.stat().st_size, source.stat().st_mtime_ns):
            raise ValueError('Original candidate changed during retention')
    except BaseException:
        # This new directory contains only copies made by this call.
        shutil.rmtree(output)
        raise
    return {'directory': relative.as_posix(), 'archive': source.name,
            'archive_SHA256': built['sha256'], 'receipt': RECEIPT,
            'receipt_SHA256': digest(output / RECEIPT)}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify', required=True, type=Path, help='Read-only check of the two received files')
    args = parser.parse_args()
    print(json.dumps(verify(args.verify)))
