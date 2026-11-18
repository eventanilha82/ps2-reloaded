#!/usr/bin/env python3
"""Qualify the candidate original SPU2 bridge on the real IOP runtime."""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import re
import signal
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from ee_reference_smoke import bounded


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def observe(path, expected):
    size = path.stat().st_size
    digest = sha(path)
    return {"bytes": size, "sha256": digest,
            "equal": size == expected["bytes"] and digest == expected["sha256"]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True,
                        help="Fresh Rust-built native GS CMake build directory")
    args = parser.parse_args()
    if sys.platform != "darwin" or platform.machine() != "arm64":
        parser.error("This build context is currently qualified only on macOS ARM64")
    native = args.build_dir.resolve(strict=True)
    origin_path = native.parent / "origin.json"
    origin = json.loads(origin_path.read_text())
    cache = (native / "CMakeCache.txt").read_text().splitlines()
    cmake = next(line.split("=", 1)[1] for line in cache if line.startswith("CMAKE_COMMAND:INTERNAL="))
    configured = next(line.split("=", 1)[1] for line in cache
                      if line.startswith("PS2_RELOADED_INPUT_REVISION:"))
    if origin.get("backend") != "metal" or origin["input_revision"] != configured:
        raise RuntimeError("Use a coherent native GS/Metal runner build")
    inputs = origin["inputs"]
    stage = Path(next(line.split("=", 1)[1] for line in cache
                      if line.startswith("PS2_RELOADED_WEB_STAGE:")))
    if not any(name.startswith("native/spu2/") for name in inputs):
        raise RuntimeError("Rebuild with Rust; this older runner has no candidate DSP inputs")
    original = Path(next(line.split("=", 1)[1] for line in cache
                         if line.startswith("PS2_RELOADED_PCSX2_SOURCE:")))
    source_pin = json.loads((ROOT / "native/spu2/source.json").read_text())
    def verify_inputs():
        for name, digest in source_pin["files"].items():
            if sha(original / name) != digest:
                raise RuntimeError("Original SPU2 input changed: " + name)
        for name, digest in inputs.items():
            if sha(ROOT / name) != digest:
                raise RuntimeError("SPU2 build input changed; rebuild with Rust: " + name)
        for name, digest in origin["stage_files"].items():
            if sha(stage / name) != digest:
                raise RuntimeError("Staged runtime changed; rebuild with Rust: " + name)
    verify_inputs()
    reference_path = ROOT / "tests/fixtures/spu2-dsp-reference.json"
    reference = json.loads(reference_path.read_text())
    if (reference["pcsx2_commit"] != source_pin["pcsx2_commit"] or
            sha(ROOT / "tests/spu2_routing_inputs.hpp") != reference["base_input_header_sha256"]):
        raise RuntimeError("SPU2 reference/input identity changed; independent recapture required")
    irq_reference_path = ROOT / "tests/fixtures/iop-dma-irq-reference.json"
    irq_reference = json.loads(irq_reference_path.read_text())
    if (irq_reference["pcsx2_commit"] != source_pin["pcsx2_commit"] or
            sha(ROOT / "native/spu2/tests/IrqInputs.hpp") != irq_reference["input_header_sha256"]):
        raise RuntimeError("IOP IRQ reference/input identity changed; independent recapture required")
    def verify_irq_reference_source():
        for name, digest in irq_reference["source_files"].items():
            if sha(original / name) != digest:
                raise RuntimeError("Original IOP reference source changed: " + name)
    verify_irq_reference_source()
    binding = {str(origin_path): sha(origin_path), str(reference_path): sha(reference_path),
               str(irq_reference_path): sha(irq_reference_path)}
    work = ROOT / ".work/spu2-native" / str(time.time_ns())
    for directory in (work, work / "home", work / "tmp", work / "cache",
                      work / "base", work / "extended", work / "state", work / "dma-fresh",
                      work / "reverb-fresh", work / "irq"):
        directory.mkdir(parents=True)
    env = {"PATH": "/usr/local/bin:/opt/homebrew/bin:/usr/bin:/bin:/usr/sbin:/sbin",
           "HOME": str(work / "home"), "TMPDIR": str(work / "tmp"),
           "XDG_CACHE_HOME": str(work / "cache"), "LC_ALL": "C",
           "SDL_AUDIODRIVER": "dummy", "PS2_GS": "off"}
    bounded([cmake, "--build", str(native), "--target", "ps2_reloaded_spu2_routing_checks",
             "ps2_reloaded_spu2_state_checks", "ps2_reloaded_iop_dma_irq_checks", "--parallel", "4"], work, env, "build", 180)
    routing = native / "spu2/ps2_reloaded_spu2_routing_checks"
    state = native / "spu2/ps2_reloaded_spu2_state_checks"
    irq = native / "spu2/ps2_reloaded_iop_dma_irq_checks"
    ninja = (native / "build.ninja").read_text().splitlines()
    for binary in (routing, state, irq):
        target = binary.relative_to(native).as_posix()
        at = next(i for i, line in enumerate(ninja) if line.startswith("build " + target + ":"))
        fields = []
        for line in ninja[at + 1:]:
            if not line.startswith("  "):
                break
            fields.append(line)
        link = "\n".join(fields)
        if "libps2game" in link or "ps2_reloaded_game_aot" in link:
            raise RuntimeError("SPU2 check unexpectedly links guest game AOT")
    for name, binary in (("routing", routing), ("state", state), ("irq", irq)):
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", "--timestamp=none", str(binary)],
                work, env, name + "-sign", 15)
        bounded(["/usr/bin/codesign", "--verify", "--strict", str(binary)], work, env, name + "-verify", 15)
    results, accepted = {}, True
    for suite, spec in reference["suites"].items():
        output = bounded([str(routing), str(work / suite), suite], work, env, suite, 30)
        if (output.count("CASE ") != len(spec["cases"]) or
                "EXPLICIT_STOP: own live-runtime SPU2 routing observation complete" not in output):
            raise RuntimeError("SPU2 observer did not finish every own input")
        rows = []
        for case in spec["cases"]:
            streams = {name: observe(work / suite / name, expected)
                       for name, expected in case["streams"].items()}
            if "input_sha256" in case:
                name = case["name"] + "-inputs.u32"
                streams[name] = observe(work / suite / name,
                    {"bytes": case["input_bytes"], "sha256": case["input_sha256"]})
            accepted &= all(item["equal"] for item in streams.values())
            rows.append({"name": case["name"], "streams": streams})
        results[suite] = rows
    text = bounded([str(state), str(work / "state")], work, env, "state", 30)
    stop = re.findall(r"EXPLICIT_STOP: own live-runtime DMA/state checks complete checks=(\d+)", text)
    if len(stop) != 1 or int(stop[0]) != 115:
        raise RuntimeError("DMA/state checks did not finish their intended scope")
    fresh = {}
    for label, stem, cycles in (("dma-fresh", "dma", 1000), ("reverb-fresh", "reverb", 787200)):
        output = bounded([str(state), str(work / label),
                          str(work / "state" / (stem + "-checkpoint.state")), str(cycles)],
                         work, env, label, 30)
        if "EXPLICIT_STOP: own fresh-process SPU2 state replay complete" not in output:
            raise RuntimeError("Fresh-process SPU2 replay did not complete")
        actual = work / label / "replayed.state"
        expected = work / "state" / (stem + "-continuous.state")
        row = {"complete_IOP_state_equal": actual.read_bytes() == expected.read_bytes(),
               "state_sha256": sha(actual)}
        if stem == "reverb":
            pcm = work / label / "replayed.pcm"
            row["PCM_equal"] = pcm.read_bytes() == (work / "state/pcm-continuous.pcm").read_bytes()
            row["PCM_sha256"] = sha(pcm)
        accepted &= row["complete_IOP_state_equal"] and row.get("PCM_equal", True)
        fresh[label] = row
    output = bounded([str(irq), str(work / "irq")], work, env, "irq", 30)
    marker = ("EXPLICIT_STOP: own live IOP IRQ-register capture complete "
              f"cases={irq_reference['cases']} completions={irq_reference['completion_cases']}")
    if marker not in output:
        raise RuntimeError("IOP IRQ-register observer did not complete every own input")
    irq_streams = {name: observe(work / "irq" / name, expected)
                   for name, expected in irq_reference["streams"].items()}
    accepted &= all(item["equal"] for item in irq_streams.values())
    verify_inputs()
    verify_irq_reference_source()
    if any(sha(Path(name)) != digest for name, digest in binding.items()):
        raise RuntimeError("Build/reference changed during SPU2 checks")
    report = {"format": 1, "strict_equal": accepted, "reference_sha256": sha(reference_path),
              "component_inputs": inputs, "staged_runtime_files": origin["stage_files"],
              "original_DSP_files_verified": source_pin["files"],
              "routing": results, "DMA_state_checks": int(stop[0]),
              "fresh_processes": fresh, "test_binary_sha256": {"routing": sha(routing), "state": sha(state), "irq": sha(irq)},
              "IOP_IRQ_cases": irq_reference["cases"],
              "IOP_IRQ_completion_cases": irq_reference["completion_cases"],
              "IOP_IRQ_streams": irq_streams,
              "IOP_IRQ_scope": irq_reference["scope"],
              "IOP_reference_source_files_verified": irq_reference["source_files"],
              "guest_CPU_started": False, "guest_game_AOT_linked": False,
              "window_or_physical_audio_opened": False,
              "game_runner_adoption": False, "scope": reference["scope"]}
    (work / "result.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({"result": str((work / "result.json").relative_to(ROOT)),
                      "strict_equal": accepted, "own_routing_cases": 20,
                      "DMA_state_checks": int(stop[0]), "fresh_processes": 2,
                      "IOP_IRQ_cases": irq_reference["cases"],
                      "IOP_IRQ_completion_cases": irq_reference["completion_cases"]}, indent=2))
    return 0 if accepted else 1


if __name__ == "__main__":
    def interrupted(_signum, _frame):
        raise KeyboardInterrupt
    signal.signal(signal.SIGINT, interrupted)
    signal.signal(signal.SIGTERM, interrupted)
    sys.exit(main())
