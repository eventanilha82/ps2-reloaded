#!/usr/bin/env python3
"""Compare real staged GS draws with independent synthetic PCSX2 SW fragments."""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import shlex
import signal
import struct
import subprocess
import time

from gs_smoke import bounded

ROOT = Path(__file__).resolve().parents[1]


def expected_pixels(events, mode):
    colors, depth = [0xFF000000] * 4096, [200 if mode == 15 else 0] * 4096
    for event in events:
        x, y, coverage, edge = event[:4]
        if mode in (16, 17) and edge:
            continue
        if mode == 18 and not (9 <= x <= 20 and 7 <= y <= 24):
            continue
        if mode == 15:
            continue
        at = y * 64 + x
        old = colors[at]
        if mode == 10 and not old & 0x80000000:
            continue
        alpha = 64 if mode in (3, 7) else coverage
        failed = mode in (9, 13) and alpha <= 100
        if failed and mode == 9:
            continue
        rgb = [int(v) for v in event[4:7]] if mode in (1, 16) else [200] * 3
        if mode in (8, 17):
            rgb = [(c * 128 + 80 * 128) >> 8 for c in rgb]
        stored_alpha = (old >> 24) if failed else alpha | (128 if mode == 11 else 0)
        result = stored_alpha << 24
        for side, source in enumerate(rgb):
            destination = (old >> (side * 8)) & 255
            value = source if mode == 4 and not alpha & 128 else ((source - destination) * alpha >> 7) + destination
            result |= (value & 255) << (8 * side)
        if mode == 12:
            result = (result & ~0xFF00FF00) | (old & 0xFF00FF00)
        colors[at] = result
        if not edge and mode != 14 and not failed:
            depth[at] = 100
    return colors, depth


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--gpu", action="store_true")
    parser.add_argument("--full", action="store_true", help="Use every geometry on GPU as well as CPU")
    parser.add_argument("--scale", type=int, choices=range(1, 9), default=1, help="Check native-grid samples inside the scaled framebuffer")
    args = parser.parse_args()
    if args.scale != 1 and not args.gpu:
        parser.error("--scale requires --gpu")
    native = args.build_dir.resolve()
    fixture = ROOT / "tests/fixtures/aa1-fragments.json.gz"
    manifest = json.loads((ROOT / "tests/fixtures/aa1-reference.json").read_text())
    assert hashlib.sha256(fixture.read_bytes()).hexdigest() == manifest["fragments_sha256"]
    data = json.loads(gzip.decompress(fixture.read_bytes()))
    cases, fragments = data["inputs"], data["fragments"]
    selected = range(len(cases)) if not args.gpu or args.full else range(0, len(cases), 16)
    tests = [(i, mode) for i in selected for mode in range(19) if mode < 16 or mode == 18 or cases[i][0] == 2]
    work = ROOT / ".work/gs-reference" / str(time.time_ns())
    work.mkdir(parents=True)
    commands = "".join(" ".join(map(str, [cases[i][0], mode, *cases[i][1:]])) + "\n" for i, mode in tests)
    (work / "inputs.txt").write_text(commands)
    libraries = shlex.split(next(s.split("=", 1)[1] for s in (native / "build.ninja").read_text().splitlines()
                                if s.startswith("  LINK_LIBRARIES =") and "libps2game.a" in s))
    libraries.remove("libps2game.a")
    upstream = ROOT / "third_party/ps2-web-recomp"
    executable = work / "gs-reference-test"
    environment = {"PATH": "/usr/bin:/bin:/usr/sbin:/sbin", "LC_ALL": "C", "TMPDIR": str(work), "PS2_GS": "off", "PS2_SCALE": str(args.scale)}
    command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", f"-I{upstream / 'runtime/include'}",
               f"-I{upstream / 'runtime/src'}", str(ROOT / "tests/gs_reference.cpp"), "-o", str(executable), *libraries]
    bounded(command, cwd=native, env=environment, log=work / "compile.log", timeout=60)
    if os.uname().sysname == "Darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(executable)], cwd=work, env=environment,
                log=work / "sign.log", timeout=15)
    with (work / "readback.bin").open("wb") as output, (work / "run.log").open("wb") as log:
        child = subprocess.Popen([str(executable), str(work / "inputs.txt"), *(["--gpu"] if args.gpu else [])],
                                 cwd=work, env=environment, stdout=output, stderr=log, start_new_session=True)
        try:
            child.wait(timeout=360 if args.gpu and args.full else 120)
        except subprocess.TimeoutExpired:
            os.killpg(child.pid, signal.SIGKILL)
            child.wait()
    assert child.returncode == 0, (child.returncode, (work / "run.log").read_text()[-2500:])
    log = (work / "run.log").read_text()
    if args.gpu:
        assert "[gpu]" in log and "software renderer" not in log and "no adapter" not in log, log
        assert f"[gs-reference] scale={args.scale}" in log, log
    failures, mismatched_pixels = [], 0
    digest = hashlib.sha256()
    with (work / "readback.bin").open("rb") as stream:
        for i, mode in tests:
            block = stream.read(8192 * 4)
            assert len(block) == 8192 * 4
            digest.update(block)
            colors, depth = expected_pixels(fragments[i], mode)
            if block == struct.pack("<8192I", *colors, *depth):
                continue
            actual = struct.unpack("<8192I", block)
            differences = []
            tolerance = 1 if mode in (1, 16) else 0
            for at in range(4096):
                got, want = actual[at], colors[at]
                if got == want and actual[4096 + at] == depth[at]:
                    continue
                if got >> 24 != want >> 24 or actual[4096 + at] != depth[at] or any(
                        abs(((got >> k) & 255) - ((want >> k) & 255)) > tolerance for k in (0, 8, 16)):
                    mismatched_pixels += 1
                    if len(differences) < 6:
                        differences.append({"x": at % 64, "y": at // 64, "expected": f"{want:08X}", "actual": f"{got:08X}",
                                            "z_expected": depth[at], "z_actual": actual[4096 + at]})
            if differences and len(failures) < 8:
                failures.append({"input": cases[i], "mode": mode, "differences": differences})
        assert stream.read(1) == b""
    result = {"cases": len(tests), "gpu": args.gpu, "scale": args.scale, "bad_pixels": mismatched_pixels, "examples": failures,
              "readback_sha256": digest.hexdigest(), "fixture_sha256": manifest["fragments_sha256"],
              "geometry_reference": "unmodified pinned PCSX2 SW fragments", "pixel_reference": "GS alpha/blend/test/mask rules applied to those fragments",
              "alpha_depth_and_flat_rgb": "exact", "gouraud_rgb_tolerance": 1, "hardware_ps2_tested": False}
    (work / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    if not mismatched_pixels:
        (work / "readback.bin").unlink()
    print(json.dumps({"work": str(work), "cases": len(tests), "gpu": args.gpu, "scale": args.scale, "bad_pixels": mismatched_pixels}))
    assert not mismatched_pixels, failures


if __name__ == "__main__":
    main()
