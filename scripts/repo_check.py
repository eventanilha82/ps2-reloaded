#!/usr/bin/env python3
"""Check publication candidates without reading ignored game/build directories."""
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys
import tomllib
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parents[1]
PRIVATE_ROOTS = {".work", ".cache", ".tools", ".git", ".codex", ".agents", ".aws", "target", "dist"}
GAME_SUFFIXES = {".iso", ".cso", ".chd", ".elf", ".irx", ".ps2", ".state", ".bin"}
HOME_PATH = re.compile(r"/(?:Users|home)/[^/\s]+/")
BINARY_HEADERS = (b"\x7fELF", b"\xcf\xfa\xed\xfe", b"\xfe\xed\xfa\xcf", b"MZ")
REVIEWED_IMAGES = {
    "assets/branding/ps2-reloaded.png": "5aa069cdf7deef1bf5a20755fd1e6001be478878ec99177507fe934ac9961678",
    "docs/screenshots/god-of-war-athens-4k.png": "b8181da5d1be37a7127bd048532eec7de747c4be5469895b0a9c407f59fe0c4e",
    "docs/screenshots/god-of-war-ii-rhodes-4k.png": "407da9fa9a59dc43fa325f74b3d938ee01e3945f01fdb91a3458f7b914499cdb",
}
TOPICS = (
    "architecture", "rendering", "audio-timing", "development", "credits",
    "research", "master-plan", "compatibility", "progress", "input",
    "memory-cards", "differential-testing", "distribution", "CONTRIBUTIONS",
)


def publication_errors(name, data):
    path = PurePosixPath(name)
    errors = []
    if path.parts[0] in PRIVATE_ROOTS or "generated" in path.parts:
        errors.append("private build/state directory")
    if path.parts[0] == "third_party" and len(path.parts) > 2:
        errors.append("vendored dependency checkout")
    if path.suffix.lower() in GAME_SUFFIXES or re.fullmatch(r"unit_[0-9a-fA-F]+\.cpp", path.name):
        errors.append("commercial input, save or generated-code filename")
    if data.startswith(BINARY_HEADERS):
        errors.append("native executable disguised as source")
    if name == "tests/fixtures/aa1-fragments.json.gz":
        return errors
    if name in REVIEWED_IMAGES and hashlib.sha256(data).hexdigest() == REVIEWED_IMAGES[name]:
        return errors
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        errors.append("unreviewed binary file")
    else:
        if "\0" in text:
            errors.append("binary data in text file")
        if HOME_PATH.search(text):
            errors.append("personal absolute path; use a public placeholder")
    return errors


def read_bytes(path):
    # Bounded read: some full EOF reads blocked on the original development host.
    with path.open("rb") as source:
        return source.read(path.stat().st_size)


def check(root=ROOT):
    result = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
                            cwd=root, capture_output=True)
    if result.returncode:
        raise RuntimeError(f"Cannot list publication inputs (git exit {result.returncode}): "
                           + result.stderr.decode("utf-8", errors="replace").strip())
    names = sorted(set(result.stdout.decode().strip("\0").split("\0")) - {""})
    issues = []
    for name in names:
        path = root / name
        if path.is_symlink():
            issues.append(f"{name}: publication symlink requires review")
            continue
        if not path.is_file():
            issues.append(f"{name}: missing file")
            continue
        data = read_bytes(path)
        issues.extend(f"{name}: {error}" for error in publication_errors(name, data))
        if path.suffix == ".md":
            for target in re.findall(r"!?\[[^\]]*\]\(([^)]+)\)", data.decode()):
                target = target.strip("<>").split("#", 1)[0]
                if not target or re.match(r"[a-zA-Z][a-zA-Z0-9+.-]*:", target):
                    continue
                destination = (path.parent / unquote(target)).resolve()
                if not destination.is_relative_to(root) or not destination.exists():
                    issues.append(f"{name}: missing or external local link {target}")
    for topic in TOPICS:
        for name in [f"docs/{topic}.md", f"docs/en/{topic}.md"]:
            if name not in names:
                issues.append(f"{name}: missing PT/EN documentation page")
    for name in ["README.en.md", "THIRD_PARTY.en.md", "CHANGELOG.en.md", "CONTRIBUTING.md"]:
        if name not in names:
            issues.append(f"{name}: missing project documentation")
    metadata = json.loads(read_bytes(root / "tests/fixtures/aa1-reference.json"))
    for file_key, hash_key in [("fixture", "fixture_sha256"), ("fragments_fixture", "fragments_sha256")]:
        path = root / "tests/fixtures" / Path(metadata[file_key]).name
        if hashlib.sha256(read_bytes(path)).hexdigest() != metadata[hash_key]:
            issues.append(f"{path.relative_to(root)}: synthetic fixture digest mismatch")
    pins = tomllib.loads(read_bytes(root / "third_party/pins.toml").decode())
    recompilers = json.loads(read_bytes(root / "tests/fixtures/recompiler-contract.json"))
    for name, expected in recompilers["generator_patch_SHA256"].items():
        if hashlib.sha256(read_bytes(root / name)).hexdigest() != expected:
            issues.append(f"{name}: requalify the whole-output EE/VU fixture for this change")
    texture = json.loads(read_bytes(root / "tests/fixtures/texture-filter-reference.json"))
    for path, expected in [(root / "tests/fixtures" / texture["fixture"], texture["fixture_sha256"]),
                           (root / texture["generator"], texture["generator_sha256"])]:
        if hashlib.sha256(read_bytes(path)).hexdigest() != expected:
            issues.append(f"{path.relative_to(root)}: synthetic texture reference digest mismatch")
    workflow = read_bytes(root / ".github/workflows/ci.yml").decode()
    for pin in pins["repository"]:
        if pin["name"] in ["rea-launcher-sdk", "ps2-web-recomp"] and pin["commit"] not in workflow:
            issues.append(f".github/workflows/ci.yml: stale pin for {pin['name']}")
        if pin["name"] == "ps2-web-recomp" and recompilers["runtime_revision"] != pin["commit"]:
            issues.append("tests/fixtures/recompiler-contract.json: stale PS2 Web Recomp revision")
    return names, issues


def main():
    names, issues = check()
    if issues:
        print("\n".join(issues), file=sys.stderr)
        return 1
    print(f"Repository check passed: {len(names)} source/evidence files, PT/EN links, synthetic digests and CI pins")
    return 0


if __name__ == "__main__":
    sys.exit(main())
