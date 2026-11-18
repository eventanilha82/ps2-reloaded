#!/usr/bin/env python3
"""Diagnose the real SPU2 mixer against offline original-source observations.

This strict diagnostic currently fails: known product differences are retained.
It neither opens a window/device nor executes a guest CPU or game archive.
"""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import shlex
import signal
import struct
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from ee_reference_smoke import bounded


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def decode(stream):
    """Decode verbatim captured samples; do not synthesize expected DSP output."""
    formats = {"s16le-stereo": ("<hh", 2), "u32le": ("<I", 1)}
    if stream.get("format") not in formats:
        raise ValueError("Unsupported audio observation format")
    fmt, channels = formats[stream["format"]]
    frames = stream["frames"]
    if type(frames) is not int or not 1 <= frames <= 512:
        raise ValueError("Invalid audio observation length")
    output, total = bytearray(), 0
    for row in stream["runs"]:
        if len(row) != channels + 1 or type(row[0]) is not int or row[0] <= 0:
            raise ValueError("Invalid captured audio run")
        total += row[0]
        if total > frames:
            raise ValueError("Captured audio run exceeds observation length")
        output.extend(struct.pack(fmt, *row[1:]) * row[0])
    if total != frames or hashlib.sha256(output).hexdigest() != stream["sha256"]:
        raise ValueError("Captured audio length or digest differs")
    return bytes(output)


def compare(actual, expected, fmt):
    if fmt not in ("u32le", "s16le-stereo"):
        raise ValueError("Unsupported audio observation format")
    word = "I" if fmt == "u32le" else "h"
    width = struct.calcsize(word)
    if len(actual) != len(expected) or len(actual) % 4:
        raise ValueError("Native audio observation is incomplete")
    a = struct.unpack(f"<{len(actual) // width}{word}", actual)
    b = struct.unpack(f"<{len(expected) // width}{word}", expected)
    mismatches = [index for index, pair in enumerate(zip(a, b)) if pair[0] != pair[1]]
    return {"values": len(a), "different_values": len(mismatches),
            "first_different_value": mismatches[0] if mismatches else None,
            "actual_sha256": hashlib.sha256(actual).hexdigest(),
            "reference_sha256": hashlib.sha256(expected).hexdigest()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True,
                        help="Existing normal AOT runner CMake directory containing libps2runtime.a")
    args = parser.parse_args()
    if sys.platform != "darwin" or platform.machine() != "arm64":
        parser.error("This native observer is currently qualified only on macOS ARM64")
    frozen = json.loads((ROOT / "tests/fixtures/spu2-routing-reference.json").read_text())
    if sha(ROOT / "tests/spu2_routing_inputs.hpp") != frozen["input_header_sha256"]:
        raise RuntimeError("Audio inputs changed; an independent reference capture is required")
    expected = {(case["name"], name): decode(stream)
                for case in frozen["cases"] for name, stream in case["streams"].items()}
    native = args.build_dir.resolve(strict=True)
    stage = native.parents[1]
    source = stage / "runtime/src/iop/spu2.cpp"
    archive = native / "libps2runtime.a"
    if not archive.is_file() or not source.is_file():
        raise RuntimeError("Use the normal AOT build directory; native GS artifacts are not this probe's input")
    row = next(line for line in (native / "build.ninja").read_text().splitlines()
               if line.startswith("  LINK_LIBRARIES =") and "libps2game.a" in line)
    libraries = shlex.split(row.split("=", 1)[1])
    libraries.remove("libps2game.a")
    if any("$" in name or "libps2game" in name for name in libraries):
        raise RuntimeError("Unexpected Ninja variables or guest AOT library in observer link")
    # bounded() runs in ROOT; archive paths must resolve against the native build.
    libraries = [str(native / name) if name.endswith(".a") and not Path(name).is_absolute() else name
                 for name in libraries]
    compiler = next(line.split("=", 1)[1] for line in (native / "CMakeCache.txt").read_text().splitlines()
                    if line.startswith("CMAKE_CXX_COMPILER:"))
    binding = {"source_sha256": sha(source), "runtime_archive_sha256": sha(archive)}
    work = ROOT / ".work/spu2-routing" / str(time.time_ns())
    for directory in (work, work / "home", work / "tmp", work / "cache", work / "output"):
        directory.mkdir(parents=True)
    env = {"PATH": "/usr/bin:/bin:/usr/sbin:/sbin", "LC_ALL": "C", "PS2_GS": "off",
           "SDL_AUDIODRIVER": "dummy", "HOME": str(work / "home"),
           "TMPDIR": str(work / "tmp"), "XDG_CACHE_HOME": str(work / "cache")}
    binary = work / "spu2-observer"
    bounded([compiler, "-std=c++20", "-O2", "-DPS2_GPU=1", "-fsanitize=signed-integer-overflow",
             "-fno-sanitize-recover=all", "-I" + str(stage / "runtime/include"),
             "-I" + str(stage / "runtime/src"), str(ROOT / "tests/spu2_routing_probe.cpp"),
             "-o", str(binary), *libraries], work, env, "build", 90)
    bounded(["/usr/bin/codesign", "--force", "--sign", "-", "--timestamp=none", str(binary)],
            work, env, "sign", 15)
    bounded(["/usr/bin/codesign", "--verify", "--strict", str(binary)], work, env, "verify", 15)
    output = bounded([str(binary), str(work / "output")], work, env, "run", 30)
    if (output.count("CASE ") != len(frozen["cases"]) or
            "EXPLICIT_STOP: own native SPU2 observation complete" not in output):
        raise RuntimeError("Observer did not finish every own input")
    rows, all_equal = [], True
    for case in frozen["cases"]:
        streams = {}
        for name, observation in case["streams"].items():
            file = work / "output" / (case["name"] + ("-env.u32" if name == "env" else "-" + name + ".pcm"))
            streams[name] = compare(file.read_bytes(), expected[case["name"], name], observation["format"])
            all_equal &= streams[name]["different_values"] == 0
        rows.append({"name": case["name"], "streams": streams})
    if binding != {"source_sha256": sha(source), "runtime_archive_sha256": sha(archive)}:
        raise RuntimeError("Runtime/source changed during the observation")
    report = {"format": 1, "strict_equal": all_equal, "cases": rows, **binding,
              "native_binary_sha256": sha(binary), "guest_CPU_started": False,
              "guest_AOT_archive_linked": False, "window_or_physical_audio_opened": False,
              "scope": frozen["scope"], "differences_normalized_or_waived": False}
    (work / "result.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({"result": str((work / "result.json").relative_to(ROOT)),
                      "strict_equal": all_equal,
                      "different_cases": sum(any(s["different_values"] for s in row["streams"].values()) for row in rows)}, indent=2))
    return 0 if all_equal else 1


if __name__ == "__main__":
    def interrupted(signum, _frame):
        raise KeyboardInterrupt
    signal.signal(signal.SIGINT, interrupted)
    signal.signal(signal.SIGTERM, interrupted)
    sys.exit(main())
