#!/usr/bin/env python3
"""Compare original-core CRT periods to finite AOT runs and state restoration."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from ee_reference_smoke import bounded
from synthetic import make_iso
from video_timing_fixture import fixture, read_result


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", type=Path, default=ROOT / "target/debug/ps2-reloaded")
    args = parser.parse_args()
    frozen_path = ROOT / "tests/fixtures/video-timing-reference.json"
    frozen = json.loads(frozen_path.read_text())
    if (frozen["format"] != 1 or frozen["provenance"]["kind"] != "unmodified-reference-core-run"
            or len(frozen["cases"]) != 6):
        raise RuntimeError("Unknown independent CRT timing evidence")
    inputs = {}
    for case in frozen["cases"]:
        elf, layout = fixture(case["mode"])
        if hashlib.sha256(elf).hexdigest() != case["elf_sha256"] or layout != case["layout"]:
            raise RuntimeError("CRT fixture changed; recapture the independent reference")
        first, last = case["samples"]
        if (last["cycles"] - first["cycles"] !=
                (last["frames"] - first["frames"]) * case["ee_cycles_per_vblank"]):
            raise RuntimeError("Inconsistent independent period samples")
        inputs[case["mode"]] = (elf, layout)
    work = ROOT / ".work/video-timing" / str(time.time_ns())
    project = work / "project"
    for name in ("games", "third_party", ".work"):
        (project / name).mkdir(parents=True)
    for source, target in [(ROOT / "scripts", project / "scripts"),
                           (ROOT / ".tools", project / ".tools"),
                           (ROOT / "third_party/ps2-web-recomp", project / "third_party/ps2-web-recomp"),
                           (ROOT / ".work/native-tools", project / ".work/native-tools")]:
        target.symlink_to(source, target_is_directory=True)
    manifest = (ROOT / "games/gow2.toml").read_text().replace('id = "gow2"', 'id = "crtprobe"').replace(
        'name = "God of War II"', 'name = "Own CRT timing fixture"')
    begin = manifest.index("boot_ids = ")
    end = manifest.index("\n", begin)
    (project / "games/crtprobe.toml").write_text(
        manifest[:begin] + 'boot_ids = ["SMOK_000.00"]' + manifest[end:])
    iso = make_iso(work / "CRT.ISO", elf=inputs["ntsc-i"][0])
    for name in ("home", "cache"):
        (work / name).mkdir()
    env = {"PATH": "/opt/homebrew/bin:/usr/bin:/bin:/usr/sbin:/sbin", "LC_ALL": "C",
           "HOME": str(work / "home"), "TMPDIR": str(work), "XDG_CACHE_HOME": str(work / "cache"),
           "PS2_GS": "off", "PS2_PEEK": "102000,20", "SDL_AUDIODRIVER": "dummy", "REA_NO_FETCH": "1"}
    cli = [str(args.cli.resolve()), "--project", str(project)]
    receipt = json.loads(bounded([*cli, "build", str(iso), "--frames", "2", "--rounds", "3"],
                                 work, env, "build", 240))
    runner = Path(receipt["runner"])
    runner_sha = sha(runner)
    original = Path(receipt["elf"]).read_bytes()
    if (runner_sha != receipt["executable_sha256"] or sha(iso) != receipt["iso_sha256"]
            or hashlib.sha256(original).hexdigest() != receipt["elf_sha256"]):
        raise RuntimeError("Own AOT build receipt mismatch")
    report = {"reference_sha256": sha(frozen_path), "runner_sha256": runner_sha,
              "receipt": str(work / "build.stdout"), "code_identical_data_variants": True,
              "scope": "Finite steady-state EE cadence and own-state restoration; no game, "
                       "physical console, initial mode-switch phase, AV sync or host FPS acceptance",
              "cases": [], "state_restoration": []}
    (work / "result.json").write_text(json.dumps(dict(report, complete=False), indent=2) + "\n")

    def run(mode, frames, label, extra=()):
        elf, layout = inputs[mode]
        # The compiled instruction bytes are identical. Only own input words
        # differ; this direct component run does not forge a game build receipt.
        if (elf[:0x2100] + elf[0x2114:] != original[:0x2100] + original[0x2114:]
                or len(elf) != len(original)):
            raise RuntimeError("Data variant changes compiled code or ELF structure")
        path = work / (mode + ".elf")
        path.write_bytes(elf)
        command = [str(runner), str(path), "--frames", str(frames), *extra]
        if mode == "uninitialized":
            command += ["--ntsc"]
        bounded(command, work, env, label, 30)
        log = (work / (label + ".stdout")).read_text() + (work / (label + ".stderr")).read_text()
        result = read_result(log, layout, frames)
        result.update(label=label, elf_sha256=sha(path))
        return result

    for case in frozen["cases"]:
        mode, period = case["mode"], case["ee_cycles_per_vblank"]
        samples = [run(mode, n, f"{mode}-{n}") for n in (120, 240, 1200, 2400)]
        errors = []
        for first, last in ((samples[0], samples[1]), (samples[2], samples[3])):
            error = last["cycles"] - first["cycles"] - (last["frames"] - first["frames"]) * period
            # The own idle loop is one branch and its delay slot. Its dispatch
            # overshoot is bounded by two EE cycles, independent of frame count.
            if abs(error) > 2:
                raise RuntimeError(f"{mode}: accumulated CRT cadence error {error} EE cycles")
            errors.append(error)
        report["cases"].append({"mode": mode, "period": period, "samples": samples,
                                "interval_errors_EE_cycles": errors, "absolute_tolerance_EE_cycles": 2})

    for mode in ("ntsc-p", "pal-p"):
        continuous, seed, resumed = (work / (mode + suffix) for suffix in
                                     ("-continuous.state", "-seed.state", "-resumed.state"))
        straight = run(mode, 2401, mode + "-continuous", ["--save-state", f"2400:{continuous}"])
        run(mode, 1201, mode + "-seed", ["--save-state", f"1200:{seed}"])
        loaded = run(mode, 2401, mode + "-resumed", ["--load-state", str(seed),
                                                   "--save-state", f"2400:{resumed}"])
        resumed_log = (work / f"{mode}-resumed.stderr").read_text().splitlines()
        if "[state] loaded frame 1200" not in resumed_log:
            raise RuntimeError("The runner did not restore the measured CRT checkpoint")
        if straight["cycles"] != loaded["cycles"]:
            raise RuntimeError("Loading a state changed CRT cadence/deadline")
        for path in (continuous, seed, resumed):
            with path.open("rb") as source:
                magic, version = struct.unpack("<8sI", source.read(12))
            # The standard writer includes EE accumulator history in format 24.
            if magic != b"PS2STATE" or version != 24:
                raise RuntimeError("Unexpected normal snapshot layout")
        report["state_restoration"].append({"mode": mode, "continuous": straight,
            "resumed": loaded, "continuous_snapshot_sha256": sha(continuous),
            "seed_snapshot_sha256": sha(seed), "resumed_snapshot_sha256": sha(resumed),
            "whole_own_snapshot_equal": continuous.read_bytes() == resumed.read_bytes(),
            "format": version, "scope": "Own idle program, same frames/cycles and completed mailbox"})
    if sha(runner) != runner_sha or sha(iso) != receipt["iso_sha256"]:
        raise RuntimeError("Timing input or runner changed during qualification")
    report["complete"] = True
    (work / "result.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({"work": str(work), "mode_cases": len(report["cases"]),
                      "native_runs": 30, "state_restorations": len(report["state_restoration"]),
                      "whole_own_snapshots_equal": all(r["whole_own_snapshot_equal"]
                                                       for r in report["state_restoration"]),
                      "failures": 0}))


if __name__ == "__main__":
    main()
