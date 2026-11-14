#!/usr/bin/env python3
"""Normalize project-local CMake/Ninja signatures for macOS development.

Taskgated rejected the PyPI wheel's Developer ID signature intermittently on
the tested host, even though codesign --verify accepted its on-disk seal.
This is not distribution signing or notarization.
"""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    if sys.platform != "darwin":
        return
    candidates = list((ROOT / ".tools/python/lib").glob("python*/site-packages/cmake/data/bin/cmake"))
    if len(candidates) != 1:
        raise SystemExit("Cannot locate the project-local CMake binary")
    runtime_tools = "--runtime-tools" in sys.argv
    adapted = "--adapted" in sys.argv
    directory = ROOT / ".work/native-tools" / ("adapted" if adapted else "")
    artifacts = [("eerecomp", directory / "eerecomp"), ("vurecomp", directory / "vurecomp")] if runtime_tools else [("cmake", candidates[0]), ("ninja", ROOT / ".tools/python/bin/ninja")]
    allowed = (ROOT / (".work/native-tools" if runtime_tools else ".tools")).resolve()
    for name, candidate in artifacts:
        binary = candidate.resolve()
        if not binary.is_relative_to(allowed):
            raise SystemExit("Refusing to sign a tool outside the project-owned tool directories")
        prefix = "adapted-" if adapted else ""
        backup = ROOT / f".work/tool-signing/{prefix}{name}.original"
        backup.parent.mkdir(parents=True, exist_ok=True)
        if not backup.exists():
            shutil.copy2(binary, backup)
        # A valid on-disk seal did not prevent Taskgated from rejecting a reused
        # vnode on this host. Always sign a fresh inode before installing it.
        # This also breaks uv wheel hard links without changing the shared cache.
        with tempfile.NamedTemporaryFile(prefix=f".{name}.signing-", dir=binary.parent, delete=False) as scratch:
            temporary = Path(scratch.name)
        try:
            shutil.copy2(binary, temporary)
            subprocess.run(["/usr/bin/codesign", "--force", "--sign", "-", str(temporary)], check=True, timeout=30)
            subprocess.run(["/usr/bin/codesign", "--verify", "--strict", str(temporary)], check=True, timeout=30)
            temporary.replace(binary)
        finally:
            temporary.unlink(missing_ok=True)
        subprocess.run(["/usr/bin/codesign", "--verify", "--strict", str(binary)], check=True, timeout=30)
        print(f"Verified local development signature for {name}", flush=True)


if __name__ == "__main__":
    main()
