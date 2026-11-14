#!/usr/bin/env python3
"""Build an original EE fixture and compare every byte to its frozen reference."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import signal
import struct
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from ee_fixture import fixture as ee_fixture, read_mailbox
from fpu_control_fixture import fixture as fpu_control_fixture
from fpu_div_fixture import fixture as fpu_div_fixture
from synthetic import make_iso

GENERATORS = {"ee": ee_fixture, "fpu-control": fpu_control_fixture, "fpu-div": fpu_div_fixture}


def bounded(command, directory, env, name, timeout):
    with (directory / f"{name}.stdout").open("wb") as out, (directory / f"{name}.stderr").open("wb") as err:
        child = subprocess.Popen(command, cwd=ROOT, env=env, stdin=subprocess.DEVNULL,
                                 stdout=out, stderr=err, start_new_session=True)
        try:
            (directory / f"{name}-process.json").write_text(json.dumps(
                {"pid": child.pid, "command": command}, indent=2) + "\n")
            child.wait(timeout=timeout)
        finally:
            # The CLI handles SIGINT cooperatively and owns separate child
            # groups. Give it time to stop/reap them before escalation.
            for requested_signal in (signal.SIGINT, signal.SIGTERM):
                if child.poll() is not None:
                    break
                try:
                    os.killpg(child.pid, requested_signal)
                except ProcessLookupError:
                    pass
                try:
                    child.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    continue
            if child.poll() is None:
                try:
                    os.killpg(child.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
            child.wait()
    if child.returncode:
        raise RuntimeError(f"{name} exited {child.returncode}; logs: {directory}")
    return (directory / f"{name}.stdout").read_text()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", type=Path, default=ROOT / "target/debug/ps2-reloaded")
    parser.add_argument("--suite", choices=tuple(GENERATORS), default="ee")
    args = parser.parse_args()
    elf, layout = GENERATORS[args.suite]()
    reference = args.suite + "-reference.json"
    frozen = json.loads((ROOT / "tests/fixtures" / reference).read_text())
    if hashlib.sha256(elf).hexdigest() != frozen["elf_sha256"] or layout != frozen["layout"]:
        raise RuntimeError("Fixture identity changed; an independent reference capture/review is required")
    expected = struct.pack(f"<{len(frozen['mailbox_words'])}I", *(int(w, 16) for w in frozen["mailbox_words"]))
    if len(expected) != layout["bytes"] or hashlib.sha256(expected).hexdigest() != frozen["mailbox_sha256"]:
        raise RuntimeError("Frozen mailbox identity differs")

    work = ROOT / ".work/ee-differential" / str(time.time_ns())
    project = work / "project"
    for name in ("games", "third_party", ".work"):
        (project / name).mkdir(parents=True, exist_ok=True)
    for source, target in [(ROOT / "scripts", project / "scripts"),
                           (ROOT / ".tools", project / ".tools"),
                           (ROOT / "third_party/ps2-web-recomp", project / "third_party/ps2-web-recomp"),
                           (ROOT / ".work/native-tools", project / ".work/native-tools")]:
        target.symlink_to(source, target_is_directory=True)
    manifest = (ROOT / "games/gow2.toml").read_text().replace('id = "gow2"', 'id = "eeprobe"').replace(
        'name = "God of War II"', 'name = "Original EE differential fixture"')
    begin = manifest.index("boot_ids = ")
    end = manifest.index("\n", begin)
    manifest = manifest[:begin] + 'boot_ids = ["SMOK_000.00"]' + manifest[end:]
    (project / "games/eeprobe.toml").write_text(manifest)
    iso = make_iso(work / "EE.ISO", elf=elf)
    iso_sha = hashlib.sha256(iso.read_bytes()).hexdigest()
    env = {"PATH": "/opt/homebrew/bin:/usr/bin:/bin:/usr/sbin:/sbin", "LC_ALL": "C",
           "TMPDIR": str(work), "PS2_GS": "off", "SDL_AUDIODRIVER": "dummy", "REA_NO_FETCH": "1",
           "PS2_PEEK": f"{layout['mailbox']:x},{layout['bytes']:x}"}
    cli = [str(args.cli.resolve()), "--project", str(project)]
    receipt = json.loads(bounded([*cli, "build", str(iso), "--frames", "2", "--rounds", "3"],
                                 work, env, "build", 300))
    if receipt["elf_sha256"] != frozen["elf_sha256"] or receipt["iso_sha256"] != iso_sha:
        raise RuntimeError("Build receipt input identity differs")
    if args.suite == "fpu-div":
        include = Path(receipt["runner"]).parents[2] / "runtime/include"
        converter = work / "fpu-rounding"
        bounded(["clang++", "-std=c++20", "-O2", "-I", str(include),
                 str(ROOT / "tests/fpu_rounding.cpp"), "-o", str(converter)],
                work, env, "rounding-build", 30)
        bounded([str(converter)], work, env, "rounding-run", 5)
    bounded([*cli, "run", "eeprobe", "--headless", "--frames", "2", "--timeout", "30"],
            work, env, "run", 45)
    logs = list((project / ".work/ps2recomp/logs").glob("eeprobe-*.log"))
    if len(logs) != 1:
        raise RuntimeError("Expected one owned native run log")
    text = logs[0].read_text()
    actual = read_mailbox(text, layout, 2)
    mismatches = []
    for case in layout["cases"]:
        at = case["offset"]
        if actual[at:at + 16] != expected[at:at + 16]:
            mismatches.append({"case": case["name"], "actual": actual[at:at + 16].hex(),
                               "reference": expected[at:at + 16].hex()})
    result = {"suite": args.suite, "fixture_sha256": frozen["elf_sha256"], "iso_sha256": iso_sha,
              "runner_sha256": receipt["executable_sha256"],
              "cases": len(layout["cases"]), "mailbox_bytes": len(actual),
              "mailbox_equal": actual == expected, "mismatches": mismatches,
              "native_mailbox": actual.hex(), "mailbox_sha256": hashlib.sha256(actual).hexdigest(),
              "native_log": str(logs[0].relative_to(ROOT)),
              "stop": next(line for line in text.splitlines() if "[ee] stopped after" in line),
              "runtime_rev": receipt["runtime_rev"], "sdk_rev": receipt["sdk_rev"],
              "source_iso_unchanged": hashlib.sha256(iso.read_bytes()).hexdigest() == iso_sha}
    (work / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    if actual != expected or not result["source_iso_unchanged"]:
        raise RuntimeError(f"EE reference mismatch; details: {work / 'result.json'}")
    print(f"[ee-reference:{args.suite}] {result['cases']} cases passed; all {len(actual)} mailbox bytes equal")
    print(json.dumps({"work": str(work.relative_to(ROOT)), "result": "passed"}))


if __name__ == "__main__":
    def interrupted(signum, frame):
        raise KeyboardInterrupt
    signal.signal(signal.SIGINT, interrupted)
    signal.signal(signal.SIGTERM, interrupted)
    main()
