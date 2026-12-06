#!/usr/bin/env python3
"""Exercise inspect -> recompile -> native ARM64 -> verify -> run, no ISO needed."""
import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", type=Path, default=ROOT / "target/debug/ps2-reloaded")
    parser.add_argument("--gpu", action="store_true", help="Require GPU comparison for synthetic GS tests")
    parser.add_argument("--max-scale", type=int, choices=range(1, 9), default=3,
                        help="Highest internal scale to exercise on the selected GPU")
    args = parser.parse_args()
    if not args.gpu and args.max_scale != 3:
        parser.error("--max-scale requires --gpu")
    gs_spec = importlib.util.spec_from_file_location("gs_smoke", ROOT / "scripts/gs_smoke.py")
    gs_harness = importlib.util.module_from_spec(gs_spec)
    gs_spec.loader.exec_module(gs_harness)
    signal.signal(signal.SIGTERM, gs_harness.interrupted)
    spec = importlib.util.spec_from_file_location("synthetic", ROOT / "tests/synthetic.py")
    fixture = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(fixture)
    work = ROOT / ".work" / f"smoke d'Ação {time.time_ns()}"
    project = work / "project"
    (project / "games").mkdir(parents=True)
    (project / "third_party").mkdir()
    (project / ".work").mkdir()
    for source, target in [
        (ROOT / "scripts", project / "scripts"), (ROOT / ".tools", project / ".tools"),
        (ROOT / "third_party/ps2-web-recomp", project / "third_party/ps2-web-recomp"),
        (ROOT / ".work/native-tools", project / ".work/native-tools"),
    ]:
        target.symlink_to(source, target_is_directory=True)
    manifest = (ROOT / "games/gow2.toml").read_text().replace('id = "gow2"', 'id = "smoke"').replace('name = "God of War II"', 'name = "Synthetic EE fixture"')
    begin = manifest.index("boot_ids = ")
    end = manifest.index("\n", begin)
    manifest = manifest[:begin] + 'boot_ids = ["SMOK_000.00"]' + manifest[end:]
    (project / "games/smoke.toml").write_text(manifest)
    iso = fixture.make_iso(work / "Jogos d'Ação" / "Fixture.ISO",
                           cnf=b"boot2 = CDROM0:/smok_000.00;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n")
    before = hashlib.sha256(iso.read_bytes()).hexdigest()
    cli = [str(args.cli.resolve()), "--project", str(project)]
    environment = dict(os.environ, PS2_PEEK="102000,40")

    def run(*options):
        result = subprocess.run([*cli, *options], env=environment, capture_output=True, text=True, timeout=600)
        print(result.stderr, end="")
        if result.returncode:
            raise RuntimeError(result.stdout + result.stderr)
        return result.stdout

    inspected = json.loads(run("inspect", str(iso)))
    assert inspected["game_id"] == "smoke" and inspected["sha256"] == before
    assert inspected["revision_status"] == "fingerprinted-unverified"
    receipt = json.loads(run("build", str(iso), "--frames", "2", "--rounds", "2"))
    # An older cache has no scale-report capability. Refuse a scaled launch
    # before starting it, then restore this synthetic receipt exactly.
    receipt_path = project / ".work/ps2recomp/games/smoke/build.json"
    saved_receipt = receipt_path.read_bytes()
    legacy_receipt = json.loads(saved_receipt)
    legacy_receipt.pop("scale_report_version")
    existing_logs = set((project / ".work/ps2recomp/logs").glob("smoke-*.log"))
    try:
        receipt_path.write_text(json.dumps(legacy_receipt, indent=2) + "\n")
        refused = subprocess.run([*cli, "run", "smoke", "--headless", "--frames", "2", "--scale", "2"],
                                 env=environment, capture_output=True, text=True, timeout=15)
        if refused.returncode == 0 or "needs refresh-runtime" not in refused.stderr:
            raise RuntimeError(f"Legacy scaled runner was not refused before launch: "
                               f"exit {refused.returncode}; {refused.stderr[-1200:]}")
        if set((project / ".work/ps2recomp/logs").glob("smoke-*.log")) != existing_logs:
            raise RuntimeError("Legacy scale refusal started a runner")
    finally:
        receipt_path.write_bytes(saved_receipt)
    # The full matrix includes ordered uploads, source provenance and sampling.
    # Allow inner cancellation to finish before escalating this supervisor.
    gs_log = work / "gs-smoke.log"
    gs_harness.bounded([sys.executable, str(ROOT / "scripts/gs_smoke.py"),
                        "--build-dir", str(Path(receipt["runner"]).parent),
                        "--max-scale", str(args.max_scale),
                        *(["--gpu"] if args.gpu else [])], cwd=ROOT, env=environment,
                       log=gs_log, timeout=360, grace=8)
    print(gs_log.read_text(), end="")
    reference_modes = [(False, 1)]
    if args.gpu:
        reference_modes += [(True, 1)]
        if args.max_scale != 1:
            reference_modes += [(True, args.max_scale)]
    for gpu, scale in reference_modes:
        subprocess.run([sys.executable, str(ROOT / "scripts/gs_reference_smoke.py"),
                        "--build-dir", str(Path(receipt["runner"]).parent),
                        "--scale", str(scale),
                        *(["--gpu"] if gpu else [])], check=True, timeout=150)
    print(run("verify", "smoke"), end="")
    print(run("run", "smoke", "--headless", "--frames", "2", "--timeout", "30"), end="")
    if args.gpu:
        # The product CLI must propagate the requested scale and require the
        # runtime's effective-scale confirmation, including at the new ceiling.
        scaled = subprocess.run([*cli, "run", "smoke", "--headless", "--frames", "2",
                                 "--timeout", "30", "--scale", str(args.max_scale)],
                                env={**environment, "PS2_GS": "gpu"},
                                capture_output=True, text=True, timeout=45)
        if scaled.returncode:
            raise RuntimeError(scaled.stdout + scaled.stderr)
        print(scaled.stderr, end="")
    logs = sorted((project / ".work/ps2recomp/logs").glob("smoke-*.log"))
    text = logs[-1].read_text()
    for expected in [
        "[ee] halted: Exit",
        "[peek] 00102000: 0000000C 00000000 00000000 FFFFFFFF",
        "[peek] 00102010: 40400000 00000000 00000000 00000000",
        "[peek] 00102030: 01234567 89ABCDEF 13579BDF 2468ACE0",
    ]:
        if expected not in text:
            raise AssertionError(f"Missing {expected!r}\n{text}")
    # Rebuilds never target the persistent memory card directory. Verification
    # and process execution also preserve an existing player-owned marker.
    marker = Path(receipt["save_dir"]) / "player-save-marker"
    marker.write_text("preserve me")
    native = Path(receipt["runner"]).parent
    generated = native.parent.parent / "generated/smoke"
    translated = {p.name: (hashlib.sha256(p.read_bytes()).hexdigest(), p.stat().st_mtime_ns)
                  for p in generated.glob("*.cpp")}
    objects = {str(p): p.stat().st_mtime_ns for p in (native / "CMakeFiles/ps2game.dir").rglob("*.o")}
    upstream_blit = ROOT / "third_party/ps2-web-recomp/runtime/src/gs/gpu/blit.wgsl"
    original_blit = upstream_blit.read_bytes()
    staged_blit = native.parent.parent / "runtime/src/gs/gpu/blit.wgsl"
    staged_runtime = native.parent.parent / "runtime/src"
    stop_sources = [staged_runtime / name for name in ("gs/gs.cpp", "gs/gs.hpp", "gs/gpu/gpu.cpp", "system.cpp")]
    stop_before = [(hashlib.sha256(path.read_bytes()).hexdigest(), path.stat().st_mtime_ns) for path in stop_sources]
    obsolete_blit = staged_blit.with_name("blit.wgsl.obsolete")
    # Replace the staging symlink itself; never write through it into upstream.
    obsolete_blit.write_bytes(original_blit + b"\n// synthetic obsolete presentation policy\n")
    obsolete_blit.replace(staged_blit)
    assert upstream_blit.read_bytes() == original_blit
    refreshed = json.loads(run("refresh-runtime", "smoke"))
    assert staged_blit.read_bytes() == original_blit
    assert upstream_blit.read_bytes() == original_blit
    assert refreshed["elf_sha256"] == receipt["elf_sha256"]
    assert refreshed["generated_units"] == receipt["generated_units"]
    assert refreshed["save_dir"] == receipt["save_dir"]
    assert marker.read_text() == "preserve me"
    assert [(hashlib.sha256(path.read_bytes()).hexdigest(), path.stat().st_mtime_ns) for path in stop_sources] == stop_before
    assert translated == {p.name: (hashlib.sha256(p.read_bytes()).hexdigest(), p.stat().st_mtime_ns)
                          for p in generated.glob("*.cpp")}
    assert objects == {str(p): p.stat().st_mtime_ns for p in (native / "CMakeFiles/ps2game.dir").rglob("*.o")}
    run("run", "smoke", "--headless", "--frames", "2", "--timeout", "30")
    assert marker.read_text() == "preserve me"
    assert hashlib.sha256(iso.read_bytes()).hexdigest() == before
    # Identity checks must refuse a corrupted executable, then accept the
    # restored original. No copyrighted or user-supplied data involved.
    runner = Path(receipt["runner"])
    original = runner.read_bytes()
    runner.write_bytes(original + b"tampered")
    rejected = subprocess.run([*cli, "verify", "smoke"], capture_output=True, text=True)
    runner.write_bytes(original)
    assert rejected.returncode != 0 and "Runner SHA-256 differs" in rejected.stderr
    run("verify", "smoke")
    # A launch must also work after a byte-for-byte restored artifact; on
    # macOS the earlier vnode may have been marked invalid by Taskgated.
    run("run", "smoke", "--headless", "--frames", "2", "--timeout", "30")
    # Exercise the incremental VU command with an original two-pair program.
    # Derive its key with the pinned runtime helper, never with game bytes.
    recordings = work / "synthetic-vu"
    recordings.mkdir()
    maker_source = work / "make_vu.cpp"
    maker_source.write_text(r'''
#include "ps2/vu_ops.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
int main(int argc, char **argv) {
    std::uint8_t code[16384]{};
    const std::uint32_t pairs[]{0x8000033C, 0x400002FF, 0x8000033C, 0x000002FF};
    std::memcpy(code, pairs, sizeof pairs);
    const auto key = ps2::vu::program_key(code, ps2::vu::reachable(code, 16383u, 0u), 0u);
    char name[64]; std::snprintf(name, sizeof name, "%016llX_0000.bin", static_cast<unsigned long long>(key));
    std::ofstream out(std::filesystem::path(argv[1]) / name, std::ios::binary);
    out.write(reinterpret_cast<const char *>(code), sizeof code);
    return out ? 0 : 1;
}
''')
    maker = work / "make_vu"
    subprocess.run(["clang++", "-std=c++20", "-O1", "-I", str(ROOT / "third_party/ps2-web-recomp/runtime/include"),
                    str(maker_source), "-o", str(maker)], check=True, timeout=60)
    subprocess.run([str(maker), str(recordings)], check=True, timeout=10)
    receipt = json.loads(run("compile-vu", "smoke", str(recordings)))
    assert "1 VU1 programs" in Path(receipt["build_log"]).read_text()
    run("verify", "smoke")
    run("run", "smoke", "--headless", "--frames", "2", "--timeout", "30")
    assert marker.read_text() == "preserve me"
    bad_recordings = work / "bad-vu"
    bad_recordings.mkdir()
    (bad_recordings / "0000000000000001_0000.bin").write_bytes(b"invalid length")
    rejected = subprocess.run([*cli, "compile-vu", "smoke", str(bad_recordings)], capture_output=True, text=True, timeout=30)
    assert rejected.returncode != 0 and "Invalid VU recording" in rejected.stderr
    run("verify", "smoke")
    evidence = {"status": "executed", "fixture": "original synthetic MIPS ELF in ISO9660", "game_data": False,
                "iso_unchanged": True, "host": receipt["host_os"], "arch": receipt["host_arch"],
                "runner": Path(receipt["runner"]).relative_to(ROOT).as_posix(),
                "runner_sha256": receipt["executable_sha256"],
                "build_log": Path(receipt["build_log"]).relative_to(ROOT).as_posix(),
                "run_log": logs[-1].relative_to(ROOT).as_posix(),
                "checks": ["taken branch delay slot", "branch-likely annulment", "64-bit register/store", "FPU 1+2=3", "128-bit LQ/SQ", "persistent save directory", "tamper refusal", "hostile paths", "incremental synthetic VU build", "malformed VU recording refusal", "runtime refresh preserves EE/VU sources and objects", "15 synthetic GS AA1 cases", "15 surface acquisition cases with real GPU work when --gpu", "18 GS queue wake/timeout cases", "20 keyboard/gamepad to SIO2 cases", "1600 independent AA1 geometries", "28800 CPU reference draws", "1800 Metal reference draws when --gpu", "SPSC audio exact PCM and concurrent transport", "6 real SPU2 mixer cases with overflow sanitizer", "SDL callback drains all 4800 frames"],
                "render_lifecycle_checks": ["stats ordered after queued render work", "200000 concurrent frame publications and coalesced resize pairs", "scoped Objective-C destruction before thread exit on macOS", "capacity-fault acknowledgements, guest stop, snapshot refusal and SDL/card shutdown", "warm refresh preserves current renderer-shutdown sources"],
                "card_checks": ["SIO2 write/read and debounce", "fresh process reopening", "retry after missing directory", "partial write preserves complete old card", "hard-link original preserved", "shutdown flush", "shutdown persistence error is a failed run", "truncated card refused without changes"],
                "presentation_checks": ["runtime refresh restores a stale staged blit without changing upstream or EE/VU objects; C13 smooth policy withdrawn", "6 driver-capability cases select only FIFO or advertised Mailbox; Immediate and FIFO Relaxed are never selected (when --gpu)"],
                "scanout_checks": ["31 explicit CPU PCRTC cases", f"547 CPU/Metal cases at each scale from 1x to {args.max_scale}x when --gpu", "256 ALP weights and 256 pixel-alpha values against fixed-function hardware blending", "PMODE, BGCOLOR, 16/16S/24/32-bit colors, rectangles, offsets and magnification", "asynchronous capture and present use the composed scanout"],
                "texture_checks": ["4096 original synthetic RGBA samples from official PCSX2 v2.8.2 engine screenshots", "UV and STQ, four-bit filter weights and truncation after each axis", "point and full-coverage AA1 draws exercise both samplers", f"exact CPU draws; exact GPU draws from 1x to {args.max_scale}x when --gpu", "separate process; no PCSX2 code linked to product"],
                "scripted_input_checks": ["20 parsed button/axis scenarios through actual SIO2 packets", "both sticks compose; explicit axes override only during their hold", "release boundaries and overlapping events", "script end yields to live input; port two preserved"],
                "audio_shutdown_checks": ["producer EOF precedes slow UI/renderer teardown; actual SDL dummy callback drains without shortage"],
                "synthetic_gpu_required": args.gpu,
                "maximum_internal_scale_tested": args.max_scale if args.gpu else 1,
                "scale_checks": ["fixed buffer/binding/texture boundaries and parser 1x..8x", "legacy receipt refused before launch", "effective-scale confirmation required for scaled CLI runs", "injected device failure never confirms GPU scale, mirror reports CPU 1x (when --gpu)"],
                "gameplay_validated": False}
    report = work / "result.json"
    report.write_text(json.dumps(evidence, indent=2) + "\n")
    print(f"Native smoke evidence: {report.relative_to(ROOT)}")
    print("PASS: synthetic MIPS -> existing recompiler -> native runtime; architectural outputs match explicit expectations.")


if __name__ == "__main__":
    main()
