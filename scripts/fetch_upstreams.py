#!/usr/bin/env python3
"""Fetch the explicitly pinned open-source build inputs, only in this repo."""
import argparse
import errno
import hashlib
from pathlib import Path
import shutil
import subprocess
import tempfile
import tomllib
import urllib.request
import zipfile

from workspace_paths import private_path

ROOT = Path(__file__).resolve().parents[1]


def verify_tracked_sources(destination):
    # `git status` remained blocked on SDL2 in this session. Read the pinned
    # tree and verify blob contents directly, without refreshing the index.
    tree = subprocess.check_output(["git", "-C", str(destination), "ls-tree", "-rz", "HEAD"], timeout=15)
    for entry in tree.split(b"\0"):
        if not entry:
            continue
        metadata, relative = entry.split(b"\t", 1)
        mode, kind, expected = metadata.split()
        if kind != b"blob":
            raise SystemExit("Unexpected submodule in pinned build source")
        path = destination / relative.decode("utf-8")
        if mode == b"120000":
            import os
            data = os.readlink(path).encode()
        else:
            if not path.is_file() or path.is_symlink():
                raise SystemExit(f"Missing or replaced source file: {path}")
            # A single bounded read avoids repeated EOF reads on this host's
            # Documents filesystem. A short read still fails the Git hash.
            with path.open("rb") as source:
                data = source.read(path.stat().st_size)
            if bool(path.stat().st_mode & 0o111) != (mode == b"100755"):
                raise SystemExit(f"Source executable mode changed: {path}")
        digest = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest().encode()
        if digest != expected:
            raise SystemExit(f"Source differs from pinned Git tree: {path}")


def verify_revision(destination, commit):
    result = subprocess.run(['git', '-C', str(destination), 'rev-parse', '--verify', 'HEAD'],
                            capture_output=True, text=True, timeout=15)
    if result.returncode:
        raise SystemExit(f'{destination}: could not read the checkout HEAD. '
                         'If an earlier bootstrap was interrupted, move this directory aside and retry.\n'
                         + result.stderr.strip())
    if result.stdout.strip() != commit:
        raise SystemExit(f'{destination}: unexpected revision or local changes; review manually')


def prepare_checkout(root, pin):
    relative = Path('third_party') / pin['name']
    destination = private_path(root, relative)
    commit = pin['commit']
    if not destination.exists():
        with tempfile.TemporaryDirectory(prefix='.fetch-', dir=destination.parent) as temporary:
            source = Path(temporary) / 'source'
            subprocess.run(['git', 'init', '--quiet', str(source)], check=True)
            git = ['git', '-C', str(source)]
            subprocess.run([*git, 'remote', 'add', 'origin', pin['url']], check=True)
            subprocess.run([*git, 'fetch', '--depth', '1', 'origin', commit], check=True)
            # Hash/preimage checks use raw Git bytes, independent of host line endings.
            subprocess.run([*git, '-c', 'core.autocrlf=false', '-c', 'core.eol=lf',
                            'checkout', '--detach', 'FETCH_HEAD'], check=True)
            verify_revision(source, commit)
            try:
                source.rename(destination)
            except OSError as error:
                # A concurrent bootstrap may have already published this checkout.
                if error.errno not in (errno.EEXIST, errno.ENOTEMPTY):
                    raise
            else:
                return destination
    destination = private_path(root, relative)
    verify_revision(destination, commit)
    return destination


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-sources', action='store_true')
    parser.add_argument('--sources-only', action='store_true', help='Skip platform GPU binary artifacts')
    args = parser.parse_args()
    pins = tomllib.loads((ROOT / "third_party/pins.toml").read_text())
    for pin in pins["repository"]:
        destination = prepare_checkout(ROOT, pin)
        # Builds use the pinned checkout; the runtime adapter additionally
        # refuses tracked modifications to the CPU/runtime it compiles. Full
        # source-blob audits can be requested separately below.
        if args.verify_sources:
            verify_tracked_sources(destination)
        print(f"Pinned {pin['name']} at {pin['commit']}", flush=True)
    if args.sources_only:
        return
    for pin in pins["artifact"]:
        archive = ROOT / ".cache" / f"{pin['name']}-{pin['version']}.zip"
        archive.parent.mkdir(parents=True, exist_ok=True)
        if not archive.exists():
            temporary = archive.with_suffix(".download")
            with urllib.request.urlopen(pin["url"], timeout=120) as response, temporary.open("wb") as output:
                shutil.copyfileobj(response, output)
            temporary.replace(archive)
        digest = hashlib.sha256(archive.read_bytes()).hexdigest()
        if digest != pin["sha256"]:
            raise SystemExit(f"SHA-256 mismatch for {archive}")
        destination = ROOT / ".tools/wgpu-native"
        with zipfile.ZipFile(archive) as compressed:
            for name in compressed.namelist():
                resolved = (destination / name).resolve()
                if not resolved.is_relative_to(destination.resolve()):
                    raise SystemExit("Unsafe archive path")
            compressed.extractall(destination)
        print(f"Verified {pin['name']} {digest}")


if __name__ == "__main__":
    main()

