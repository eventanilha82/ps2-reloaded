#!/usr/bin/env python3
"""Read-only upstream survey; source excerpts stay in ignored local scratch.

The JSON records what was fetched, not a compatibility certification. GitHub
issues are a bounded sample. A failed request is retained as missing evidence.
"""
import argparse
import concurrent.futures
import datetime
import hashlib
import json
from pathlib import Path
import re
import subprocess
import urllib.error
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
REPOS = {
    "akitaonrails/rea-launcher-sdk": ["Cargo.toml", "crates/rea-launcher/src/identify.rs", "crates/rea-launcher/src/saves.rs", "shell/rea-play.sh"],
    "morluto/rea": ["package.json", "pyproject.toml", "src/index.ts"],
    "ReverseEngineeringAI/Reverse-Engineer-Anything": ["pyproject.toml", "package.json", "requirements.txt"],
    "snuri00/ps2-web-recomp": ["CMakeLists.txt", "scripts/port.sh", "runtime/src/vu_jit.cpp", "host/window.cpp"],
    "KIexster/god-of-war-recomp": ["scripts/common.ps1", "config/recomp.template.toml", "src/gow_overrides.cpp", "docs/estado/datos.toml"],
    "ran-j/PS2Recomp": ["CMakeLists.txt", "ps2xRecomp/CMakeLists.txt", "ps2xRuntime/CMakeLists.txt"],
    "akitaonrails/rea-colin-mcrae": ["Cargo.toml", "src/main.rs", "THIRD_PARTY.md"],
    "akitaonrails/rea-colin-mcrae-3": ["Cargo.toml", "src/edition.rs", "src/main.rs"],
    "akitaonrails/rea-colin-mcrae-4": ["Cargo.toml", "src/edition.rs", "src/main.rs"],
    "akitaonrails/rea-dirt": ["Cargo.toml", "src/edition.rs", "src/main.rs"],
    "akitaonrails/rea-outrun-2006": ["Cargo.toml", "src/edition.rs", "src/main.rs"],
    "akitaonrails/rea-sega-rally-revo": ["Cargo.toml", "src/edition.rs", "src/main.rs"],
    "akitaonrails/rea-screamer-trilogy": ["Cargo.toml", "src/main.rs", "packaging/dosbox.pins"],
    "N64Recomp/N64Recomp": ["CMakeLists.txt", "src/main.cpp", "include/recompiler/recompiler.h"],
    "pablocpas/OpenCMR2": ["CMakeLists.txt", "src/main.cpp", "LICENSE"],
    "HarbourMasters/Shipwright": ["CMakeLists.txt", "soh/CMakeLists.txt", "soh/soh/OTRGlobals.cpp"],
    "PCSX2/pcsx2": ["CMakeLists.txt", "pcsx2/x86/iR5900.cpp", "pcsx2/GS/GS.cpp"],
    "jpd002/Play-": ["CMakeLists.txt", "Source/ee/EEExecutor.cpp", "Source/gs/GSH_Metal/GSH_Metal.mm"],
    "NationalSecurityAgency/ghidra": ["build.gradle", "Ghidra/Processors/MIPS/data/languages/mips.slaspec"],
    "gfx-rs/wgpu": ["Cargo.toml", "wgpu-hal/Cargo.toml"],
    "libsdl-org/SDL": ["CMakeLists.txt", "src/video/cocoa/SDL_cocoametalview.m"],
    "llvm/llvm-project": ["llvm/CMakeLists.txt", "llvm/lib/Target/Mips/CMakeLists.txt"],
}
CORE = set(list(REPOS)[:6])
ADDITIONAL_REPOS = {
    "YYOzcan/Tobiichi-Port": ["PS2Recomp/CMakeLists.txt", "PS2Recomp/ps2xRuntime/CMakeLists.txt", "docs/estado/datos.toml", "docs/FMV_Y_AUDIO.md", "tools/vu1/vu1n_gen.py"],
    "CodeAbhi826/God-Of-War-Recomp": ["CMakeLists.txt", "ps2xRuntime/CMakeLists.txt", "ps2xRuntime/src/lib/ps2_audio_device.cpp", "android/README.md"],
    "Waffle565/God-Of-War-Native-Port": ["docs/vu1-native-flags.md", "docs/sound.md", "tools/vu1/vu1n_gen.py", "port/levels/STATE.md"],
    "Jakeschincariol/console-skill": ["console-reverse/SKILL.md", "console-sound/SKILL.md", "console-tester/SKILL.md", "console-anywhere/SKILL.md"],
    "Vnnc1/gow-native-pc": ["engine/README.md", "engine/patches/24-audio-mix-overflow.patch", "engine/patches/36-worker-stage-wait-metrics.patch", "engine/patches/43-leaner-vu1-native-code.patch", "tools/test/vu1-task-replay.py", "games/gow2/README.md"],
    "cxldsakeb/GoW2-nativo-PS2": [".gitmodules", ".recomp.json", "config/README.md", "overrides/README.md", "launcher/CMakeLists.txt", "tools/vu1/vu1n_gen.py"],
}


def fetch(url):
    req = urllib.request.Request(url, headers={"User-Agent": "PS2-Reloaded-source-audit", "Accept": "application/vnd.github+json"})
    with urllib.request.urlopen(req, timeout=45) as response:
        return response.read()


def attempt(url, json_data=False):
    try:
        raw = fetch(url)
        return json.loads(raw) if json_data else raw.decode("utf-8", "replace")
    except (urllib.error.URLError, TimeoutError) as error:
        return {"error": str(error), "url": url}


def audit(repo):
    meta = attempt(f"https://api.github.com/repos/{repo}", True)
    if "error" in meta:
        return {"requested": repo, **meta}
    canonical = meta["full_name"]
    refs = subprocess.run(["git", "ls-remote", "--heads", "--tags", f"https://github.com/{canonical}.git"], capture_output=True, text=True, timeout=120)
    branch = meta["default_branch"]
    entries = [line.split() for line in refs.stdout.splitlines()]
    commit = next((sha for sha, name in entries if name == f"refs/heads/{branch}"), None)
    out = {
        "requested": repo, "canonical": canonical, "default_branch": branch,
        "commit": commit, "pushed_at": meta.get("pushed_at"), "archived": meta["archived"],
        "license": meta.get("license"), "fork": meta["fork"],
        "parent": meta.get("parent", {}).get("full_name"),
        "description": meta.get("description"), "refs": entries,
        "refs_error": refs.stderr if refs.returncode else None,
    }
    scratch = ROOT / ".work" / "audit" / repo.replace("/", "__")
    scratch.mkdir(parents=True, exist_ok=True)
    out["sources"] = []
    for path in ["README.md", "LICENSE", "LICENSE.md", "LICENSE-MIT", *REPOS[repo]]:
        url = f"https://raw.githubusercontent.com/{canonical}/{commit}/{path}"
        result = attempt(url)
        if isinstance(result, dict):
            out["sources"].append({"path": path, **result})
        else:
            dest = scratch / path
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_text(result)
            out["sources"].append({"path": path, "url": url, "sha256": hashlib.sha256(result.encode()).hexdigest(), "lines": len(result.splitlines())})
    issues = attempt(f"https://api.github.com/repos/{canonical}/issues?state=all&per_page=5&sort=updated", True)
    out["recent_issues_and_prs"] = [{k: i.get(k) for k in ["number", "title", "state", "html_url", "updated_at", "pull_request"]} for i in issues] if isinstance(issues, list) else issues
    if repo in CORE:
        pulls = attempt(f"https://api.github.com/repos/{canonical}/pulls?state=all&per_page=5&sort=updated", True)
        out["recent_pulls"] = [{k: i.get(k) for k in ["number", "title", "state", "html_url", "updated_at", "merged_at"]} for i in pulls] if isinstance(pulls, list) else pulls
    releases = attempt(f"https://github.com/{canonical}/releases.atom")
    out["release_feed"] = re.findall(r"<title>(.*?)</title>", releases)[:6] if isinstance(releases, str) else releases
    print(f"{repo}: {commit} ({out['license'].get('spdx_id') if out['license'] else 'NO LICENSE DETECTED'})", flush=True)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--additional", action="store_true", help="Audit the six supplementary repositories supplied by the user")
    args = parser.parse_args()
    selected = ADDITIONAL_REPOS if args.additional else REPOS.copy()
    REPOS.update(ADDITIONAL_REPOS)
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        results = list(pool.map(audit, selected))
    destination = ROOT / "docs/evidence" / ("additional-upstreams.json" if args.additional else "upstreams.json")
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(json.dumps({"checked_at": datetime.datetime.now(datetime.timezone.utc).isoformat(), "scope": "Pinned source review and bounded upstream activity samples; no game compatibility implied", "repositories": results}, indent=2) + "\n")


if __name__ == "__main__":
    main()
