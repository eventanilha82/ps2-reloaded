#!/usr/bin/env python3
"""Test the staged GS with original synthetic geometry; no ISO or game archive."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import signal
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]


def interrupted(signum, _frame):
    raise SystemExit(128 + signum)


def bounded(command, *, cwd, env, log, timeout, grace=3, expected=0):
    with log.open("wb") as output:
        child = None
        try:
            child = subprocess.Popen(command, cwd=cwd, env=env, stdout=output,
                                     stderr=subprocess.STDOUT, start_new_session=True)
            code = child.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            raise RuntimeError(f"Timed out; log: {log}") from None
        finally:
            if child is not None:
                if child.poll() is None:
                    try:
                        os.killpg(child.pid, signal.SIGTERM)
                    except ProcessLookupError:
                        pass
                    try:
                        child.wait(timeout=grace)
                    except subprocess.TimeoutExpired:
                        pass
                # Also stop any group members left after the leader exits.
                try:
                    os.killpg(child.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
                child.wait()
    if code != expected:
        raise RuntimeError(f"Exit {code}; log: {log}\n{log.read_text()[-3000:]}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--gpu", action="store_true", help="Require a real wgpu adapter; fail if unavailable")
    parser.add_argument("--max-scale", type=int, choices=range(1, 9), default=3,
                        help="Highest internal scale to exercise on the selected GPU")
    args = parser.parse_args()
    if not args.gpu and args.max_scale != 3:
        parser.error("--max-scale requires --gpu")
    native = args.build_dir.resolve()
    stage = native.parent.parent
    ninja = (native / "build.ninja").read_text()
    line = next(s for s in ninja.splitlines() if s.startswith("  LINK_LIBRARIES =") and "libps2game.a" in s)
    libraries = shlex.split(line.split("=", 1)[1])
    libraries.remove("libps2game.a")
    work = ROOT / ".work/gs-smoke" / str(time.time_ns())
    work.mkdir(parents=True)
    executable = work / "gs-aa1-test"
    environment = {"PATH": "/usr/bin:/bin:/usr/sbin:/sbin", "LC_ALL": "C",
                   "TMPDIR": str(work), "PS2_GS": "off", "PS2_SCALE": "1"}
    # Match the runtime archive: staged definitions may differ from upstream.
    runtime_flags = [f"-I{stage / 'runtime/include'}", f"-I{stage / 'runtime/src'}"]
    wgpu_flag = f"-I{stage / 'third_party/wgpu-native/include'}"
    if sys.platform == "darwin":
        # The real host lifecycle bridge is linked by tests that include window.cpp.
        monitor = work / "macos-window.o"
        command = ["clang++", "-std=c++20", "-O2", "-c",
                   f"-I{ROOT / '.tools/native/include/SDL2'}",
                   str(stage / "host/macos_window.mm"), "-o", str(monitor)]
        bounded(command, cwd=native, env=environment, log=work / "monitor-compile.log", timeout=60)
        libraries.insert(0, str(monitor))
    command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags,
               str(ROOT / "tests/gs_aa1.cpp"), "-o", str(executable), *libraries]
    bounded(command, cwd=native, env=environment, log=work / "compile.log", timeout=60)
    if sys.platform == "darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(executable)],
                cwd=work, env=environment, log=work / "sign.log", timeout=15)
    command = [str(executable)] + (["--gpu"] if args.gpu else [])
    bounded(command, cwd=work, env=environment, log=work / "run.log", timeout=40)
    print((work / "run.log").read_text(), end="")
    display_test = work / "gs-display-test"
    command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags, wgpu_flag,
               str(ROOT / "tests/gs_display.cpp"), "-o", str(display_test), *libraries]
    bounded(command, cwd=native, env=environment, log=work / "display-compile.log", timeout=60)
    if sys.platform == "darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(display_test)],
                cwd=work, env=environment, log=work / "display-sign.log", timeout=15)
    bounded([str(display_test)], cwd=work, env=environment, log=work / "display-cpu.log", timeout=15)
    print((work / "display-cpu.log").read_text(), end="")
    texture_fixture = ROOT / "tests/fixtures/texture-filter-reference.txt"
    texture_metadata = json.loads((texture_fixture.with_suffix(".json")).read_text())
    if hashlib.sha256(texture_fixture.read_bytes()).hexdigest() != texture_metadata["fixture_sha256"]:
        raise RuntimeError("Synthetic texture reference digest differs")
    texture_test = work / "gs-texture-test"
    command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags,
               str(ROOT / "tests/gs_texture.cpp"),
               "-o", str(texture_test), *libraries]
    bounded(command, cwd=native, env=environment, log=work / "texture-compile.log", timeout=60)
    if sys.platform == "darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(texture_test)],
                cwd=work, env=environment, log=work / "texture-sign.log", timeout=15)
    for mode, arguments in [("point", []), ("AA1", ["--aa1"])]:
        log = work / f"texture-cpu-{mode}.log"
        bounded([str(texture_test), str(texture_fixture), *arguments], cwd=work,
                env=environment, log=log, timeout=20)
        print(log.read_text(), end="")
    copy_order_test = work / "gs-copy-order"
    upload_order_test = work / "gs-upload-order"
    raster_bin_test = work / "gs-raster-bins"
    for name, target, marker in [
        ("copy-order", copy_order_test, "[copy-order-proof] passed:"),
        ("upload-order", upload_order_test, "[upload-order-proof] passed:"),
        ("raster-bins", raster_bin_test, "[gs-bins] passed"),
    ]:
        source = ROOT / "tests" / f"gs_{name.replace('-', '_')}.cpp"
        command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags, wgpu_flag,
                   str(source), "-o", str(target), *libraries]
        bounded(command, cwd=native, env=environment, log=work / f"{name}-compile.log", timeout=60)
        if sys.platform == "darwin":
            bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(target)],
                    cwd=work, env=environment, log=work / f"{name}-sign.log", timeout=15)
        log = work / f"{name}-proof.log"
        bounded([str(target), "--proof"], cwd=work, env=environment, log=log, timeout=60)
        diagnostic = log.read_text()
        if marker not in diagnostic:
            raise RuntimeError(f"Missing CPU {name} result; log: {log}")
        print(diagnostic, end="")
    capacity_stop = work / "gs-capacity-stop"
    command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags, wgpu_flag,
               f"-I{stage / 'host'}", f"-I{ROOT / '.tools/native/include/SDL2'}",
               str(ROOT / "tests/gs_capacity_stop.cpp"), "-o", str(capacity_stop), *libraries]
    bounded(command, cwd=native, env=environment, log=work / "capacity-stop-compile.log", timeout=60)
    if sys.platform == "darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(capacity_stop)],
                cwd=work, env=environment, log=work / "capacity-stop-sign.log", timeout=15)
    for mode in ("queue", "queue-vu", "state", "stats", "headless", "download", "host", "host-ok"):
        directory = work / f"capacity-stop-{mode}"
        log = directory.with_suffix(".log")
        bounded([str(capacity_stop), mode, str(directory)], cwd=work,
                env={**environment, "PS2_NO_VU_THREAD": "1"}, log=log, timeout=15, expected=1 if mode == "host" else 0)
        diagnostic = log.read_text()
        if mode.startswith("queue"):
            marker = f"[gs-stop] queued checks passed: mtvu={int(mode == 'queue-vu')}"
            if "[gs-stop] EE preempt observed renderer failure before halt" not in diagnostic:
                raise RuntimeError(f"Missing AOT budget boundary proof; log: {log}")
        elif mode in ("host", "host-ok"):
            marker = "[audio-output] written=576 consumed=576"
            card = bytearray(b"\xA5" * (528 * 0x4000))
            card[7 * 528:7 * 528 + 128] = b"\x3C" * 128
            stop = "GS renderer failed" if mode == "host" else "frame limit reached"
            if ((directory / "synthetic.ps2").read_bytes() != card or
                    diagnostic.count("[gs-stop] card committed") != 1 or
                    "underruns=0 concealed_frames=0 refill_callbacks=0" not in diagnostic or
                    "queued_frames=0" not in diagnostic or f": {stop}\n" not in diagnostic):
                raise RuntimeError(f"Missing host card/audio shutdown proof; log: {log}")
        else:
            marker = f"[gs-stop] runtime {mode} passed"
        reason = ("synthetic renderer failure during pending FIFO read" if mode == "download"
                  else "GS raster bins exceed storage buffer limit")
        if (marker not in diagnostic or
                diagnostic.count(f"[gs] renderer failed: {reason}") != int(mode != "host-ok")):
            raise RuntimeError(f"Missing renderer shutdown result; log: {log}")
        print(f"[gs-stop] {mode} passed")
    if args.gpu:
        provenance_test = work / "gs-provenance"
        target_sampling_test = work / "gs-target-sampling"
        gpu_flags = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags, wgpu_flag]
        reference_view = work / "gs-reference-view.o"
        bounded([*gpu_flags, "-c", str(ROOT / "tests/gs_reference_view.cpp"),
                 "-o", str(reference_view)], cwd=native, env=environment,
                log=work / "reference-view-compile.log", timeout=60)
        for source, executable, extra in [
            ("gs_provenance.cpp", provenance_test, []),
            ("gs_target_sampling.cpp", target_sampling_test, [str(reference_view)]),
        ]:
            bounded([*gpu_flags, str(ROOT / "tests" / source), "-o", str(executable),
                     *extra, *libraries], cwd=native, env=environment,
                    log=work / f"{executable.name}-compile.log", timeout=60)
            if sys.platform == "darwin":
                bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(executable)],
                        cwd=work, env=environment, log=work / f"{executable.name}-sign.log", timeout=15)
        formats_test = work / "gs-formats"
        command = [*gpu_flags,
                   str(ROOT / "tests/gs_formats.cpp"), "-o", str(formats_test), *libraries]
        bounded(command, cwd=native, env=environment, log=work / "formats-compile.log", timeout=60)
        if sys.platform == "darwin":
            bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(formats_test)],
                    cwd=work, env=environment, log=work / "formats-sign.log", timeout=15)
        decoded_pages_test = work / "gs-decoded-pages"
        command = [*gpu_flags,
                   str(ROOT / "tests/gs_decoded_pages.cpp"), "-o", str(decoded_pages_test), *libraries]
        bounded(command, cwd=native, env=environment, log=work / "decoded-pages-compile.log", timeout=60)
        if sys.platform == "darwin":
            bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(decoded_pages_test)],
                    cwd=work, env=environment, log=work / "decoded-pages-sign.log", timeout=15)
        local_copy_test = work / "gs-local-copy"
        command = [*gpu_flags,
                   str(ROOT / "tests/gs_local_copy.cpp"), "-o", str(local_copy_test), *libraries]
        bounded(command, cwd=native, env=environment, log=work / "local-copy-compile.log", timeout=60)
        if sys.platform == "darwin":
            bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(local_copy_test)],
                    cwd=work, env=environment, log=work / "local-copy-sign.log", timeout=15)
        raster_test = work / "gs-raster-workgroups"
        command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags,
                   str(ROOT / "tests/gs_raster_workgroups.cpp"), "-o", str(raster_test), *libraries]
        bounded(command, cwd=native, env=environment, log=work / "raster-compile.log", timeout=60)
        if sys.platform == "darwin":
            bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(raster_test)],
                    cwd=work, env=environment, log=work / "raster-sign.log", timeout=15)
        failed_init = work / "gs-scale-init"
        command = [*gpu_flags,
                   str(ROOT / "tests/gs_scale_init.cpp"), "-o", str(failed_init), *libraries]
        bounded(command, cwd=native, env=environment, log=work / "scale-init-compile.log", timeout=60)
        log = work / "scale-init-run.log"
        bounded([str(failed_init)], cwd=work,
                env={**environment, "PS2_SCALE": str(args.max_scale)}, log=log, timeout=20)
        text = log.read_text()
        if "[gpu] internal scale:" in text or "[gs] WebGPU unavailable, using the software renderer" not in text:
            raise RuntimeError(f"Failed initialization confirmed an effective GPU scale; log: {log}")
        print(text, end="")
        log = work / "scale-mirror-run.log"
        bounded([str(failed_init), "--mirror"], cwd=work,
                env={**environment, "PS2_SCALE": "2"}, log=log, timeout=20)
        text = log.read_text()
        if "[gpu] internal scale: requested=2 effective=1" not in text:
            raise RuntimeError(f"Mirror mode did not report native CPU presentation; log: {log}")
        print(text, end="")
        for scale in range(1, args.max_scale + 1):
            log = work / f"raster-bins-gpu-{scale}.log"
            allocation = ["--allocation"] if scale == 1 else []
            bounded([str(raster_bin_test), "--gpu", *allocation], cwd=work,
                    env={**environment, "PS2_SCALE": str(scale)}, log=log, timeout=30)
            diagnostic = log.read_text()
            expected = f"[gs-bins] ordered GPU readback: {33 * 17 * scale * scale} pixels at {scale}x"
            if (expected not in diagnostic or "[gs-bins] passed" not in diagnostic
                    or (allocation and "[gs-bins] GPU allocation:" not in diagnostic)):
                raise RuntimeError(f"Missing ordered-bin or allocation result; log: {log}")
            print(diagnostic, end="")
            for executable, marker, options in [
                (provenance_test, "[provenance] checks=", ["--cartesian"] if scale == 2 else []),
                (target_sampling_test, "[sampling] passed", []),
            ]:
                log = work / f"{executable.name}-{scale}.log"
                bounded([str(executable), *options], cwd=work,
                        env={**environment, "PS2_SCALE": str(scale), "PS2_DECODE": "0"},
                        log=log, timeout=180)
                diagnostic = log.read_text()
                if marker not in diagnostic or f"requested={scale} effective={scale}" not in diagnostic:
                    raise RuntimeError(f"Missing provenance/source sampling result; log: {log}")
                print(diagnostic, end="")
            for decode in (0, 1):
                log = work / f"formats-gpu-{scale}-decode{decode}.log"
                bounded([str(formats_test)], cwd=work,
                        env={**environment, "PS2_SCALE": str(scale), "PS2_DECODE": str(decode)},
                        log=log, timeout=90)
                diagnostic = log.read_text()
                marker = f"{13 if decode else 0} decode formats, {scale * scale} phases, scale {scale}"
                if "[gs-formats] passed:" not in diagnostic or marker not in diagnostic:
                    raise RuntimeError(f"Missing format/decode result; log: {log}")
                print(diagnostic, end="")
                log = work / f"decoded-pages-gpu-{scale}-decode{decode}.log"
                bounded([str(decoded_pages_test)], cwd=work,
                        env={**environment, "PS2_SCALE": str(scale), "PS2_DECODE": str(decode)},
                        log=log, timeout=90)
                diagnostic = log.read_text()
                if "[gs-decoded-pages] passed: 10 transfer scenarios" not in diagnostic or f"scale {scale}, decode {decode}" not in diagnostic:
                    raise RuntimeError(f"Missing physical-page coherence result; log: {log}")
                print(diagnostic, end="")
            log = work / f"local-copy-gpu-{scale}.log"
            bounded([str(local_copy_test)], cwd=work,
                    env={**environment, "PS2_SCALE": str(scale)}, log=log, timeout=180)
            diagnostic = log.read_text()
            if "[gs-local-copy] passed: 5 capacity cases, 13 raw formats" not in diagnostic or f"all {scale * scale} phases, scale {scale}" not in diagnostic:
                raise RuntimeError(f"Missing bounded local-copy result; log: {log}")
            print(diagnostic, end="")
            log = work / f"copy-order-gpu-{scale}.log"
            bounded([str(copy_order_test)], cwd=work,
                    env={**environment, "PS2_SCALE": str(scale)}, log=log, timeout=90)
            diagnostic = log.read_text()
            if (f"[copy-order] cases=23 failed=0 scale={scale} phases={scale * scale}" not in diagnostic
                    or "[copy-order] resource controls passed:" not in diagnostic
                    or "[copy-order] slot7 passed:" not in diagnostic):
                raise RuntimeError(f"Missing ordered-copy/group result; log: {log}")
            print(diagnostic, end="")
            log = work / f"upload-order-gpu-{scale}.log"
            bounded([str(upload_order_test)], cwd=work,
                    env={**environment, "PS2_SCALE": str(scale)}, log=log, timeout=90)
            diagnostic = log.read_text()
            if (f"[upload-order] cases=54 failed=0 scale={scale} phases={scale * scale}" not in diagnostic
                    or "[upload-order] cached-source control passed" not in diagnostic):
                raise RuntimeError(f"Missing ordered-upload result; log: {log}")
            print(diagnostic, end="")
            log = work / f"raster-gpu-{scale}.log"
            bounded([str(raster_test)], cwd=work,
                    env={**environment, "PS2_SCALE": str(scale)}, log=log, timeout=90)
            diagnostic = log.read_text()
            if f"all {scale * scale} subpixel phases, scale {scale}" not in diagnostic:
                raise RuntimeError(f"Missing full-subpixel raster result; log: {log}")
            print(diagnostic, end="")
            log = work / f"display-gpu-{scale}.log"
            bounded([str(display_test), "--gpu"], cwd=work,
                    env={**environment, "PS2_SCALE": str(scale)}, log=log, timeout=30)
            diagnostic = log.read_text()
            if f"547 cases passed (CPU/Metal, scale {scale})" not in diagnostic:
                raise RuntimeError(f"Missing scaled scanout result; log: {log}")
            print(diagnostic, end="")
            for mode, arguments in [("point", []), ("AA1", ["--aa1"])]:
                log = work / f"texture-gpu-{mode}-{scale}.log"
                bounded([str(texture_test), str(texture_fixture), "--gpu", *arguments], cwd=work,
                        env={**environment, "PS2_SCALE": str(scale)}, log=log, timeout=30)
                diagnostic = log.read_text()
                expected = f"{mode} passed: 4096 RGBA samples, 16 cases, 0 mismatches (GPU, scale {scale})"
                if expected not in diagnostic:
                    raise RuntimeError(f"Missing scaled texture result; log: {log}")
                print(diagnostic, end="")
    if args.gpu:
        surface_test = work / "gs-surface-test"
        command = [*gpu_flags, f"-I{ROOT}",
                   str(ROOT / "tests/gs_surface.cpp"), "-o", str(surface_test), *libraries]
        bounded(command, cwd=native, env=environment, log=work / "surface-compile.log", timeout=60)
        if sys.platform == "darwin":
            bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(surface_test)],
                    cwd=work, env=environment, log=work / "surface-sign.log", timeout=15)
        bounded([str(surface_test)], cwd=work, env=environment, log=work / "surface-run.log", timeout=30)
        print((work / "surface-run.log").read_text(), end="")
    queue_test = work / "gs-queue-test"
    command = ["clang++", "-std=c++20", "-O2", *runtime_flags, str(ROOT / "tests/gs_queue.cpp"),
               "-o", str(queue_test), *libraries]
    bounded(command, cwd=native, env=environment, log=work / "queue-compile.log", timeout=60)
    if sys.platform == "darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(queue_test)],
                cwd=work, env=environment, log=work / "queue-sign.log", timeout=15)
    bounded([str(queue_test)], cwd=work, env=environment, log=work / "queue-run.log", timeout=10)
    print((work / "queue-run.log").read_text(), end="")
    card_test = work / "memory-card-test"
    command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags,
               str(ROOT / "tests/memory_card.cpp"),
               "-o", str(card_test), *libraries]
    bounded(command, cwd=native, env=environment, log=work / "card-compile.log", timeout=60)
    if sys.platform == "darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(card_test)],
                cwd=work, env=environment, log=work / "card-sign.log", timeout=15)
    for mode in ["new", "persist", "reopen", "retry", "partial", "hardlink", "shutdown", "shutdown-failure", "truncated"]:
        directory = work / "cards" / ("persist" if mode == "reopen" else mode)
        log = work / f"card-{mode}.log"
        bounded([str(card_test), mode, str(directory)], cwd=work, env=environment, log=log, timeout=15)
        print(next(line for line in reversed(log.read_text().splitlines()) if line.startswith("[memory-card]")))
    # Capture registrations at the boundary, then invoke the actual staged
    # cdvdman/CDVDFSV bodies with a frozen test-only wall clock.
    clock_objects = []
    for name in ("cdvd", "cdvdfsv"):
        target = work / f"clock-{name}.o"
        command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1",
                   "-Dregister_hle=clock_test_register_hle",
                   "-Dregister_hle_server=clock_test_register_server",
                   f"-I{stage / 'runtime/src/iop'}", *runtime_flags,
                   "-c", str(stage / f"runtime/src/iop/{name}.cpp"), "-o", str(target)]
        bounded(command, cwd=native, env=environment, log=work / f"clock-{name}-compile.log", timeout=60)
        clock_objects.append(str(target))
    clock_test = work / "cdvd-clock-test"
    command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags,
               str(ROOT / "tests/cdvd_clock.cpp"), *clock_objects,
               "-o", str(clock_test), *libraries]
    bounded(command, cwd=native, env=environment, log=work / "clock-link.log", timeout=60)
    if sys.platform == "darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(clock_test)],
                cwd=work, env=environment, log=work / "clock-sign.log", timeout=15)
    for index, timezone in enumerate(("UTC", "Etc/GMT+12", "Etc/GMT-14")):
        log = work / f"clock-{index}.log"
        bounded([str(clock_test)], cwd=work, env={**environment, "TZ": timezone}, log=log, timeout=15)
        print(log.read_text(), end="")
    input_test = work / "window-input-test"
    command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", *runtime_flags,
               f"-I{stage / 'host'}", f"-I{ROOT / '.tools/native/include/SDL2'}",
               str(ROOT / "tests/window_input.cpp"), "-o", str(input_test), *libraries]
    bounded(command, cwd=native, env=environment, log=work / "input-compile.log", timeout=60)
    if sys.platform == "darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(input_test)],
                cwd=work, env=environment, log=work / "input-sign.log", timeout=15)
    bounded([str(input_test)], cwd=work, env=environment, log=work / "input-run.log", timeout=10)
    print((work / "input-run.log").read_text(), end="")
    # Additional runtime checks. AA1 reference facts come from a separate
    # PCSX2 SW tool; no PCSX2 code is linked into the product.
    for name, source, extra, arguments in [
        ("gpu-scale", "tests/gpu_scale.cpp", [], []),
        ("vram-pages", "tests/vram_pages.cpp", [], []),
        ("script-input", "tests/script_input.cpp", [], []),
        ("gs-stats", "tests/gs_stats.cpp", ["-pthread"], []),
        ("render-handoff", "tests/render_handoff.cpp", ["-pthread"], []),
        ("aa1-reference", "tests/aa1_geometry.cpp", [], [str(ROOT / "tests/fixtures/aa1-reference.txt")]),
        ("audio-output", "tests/audio_output.cpp", ["-pthread"], []),
        ("spu2-mix", "tests/spu2_mix.cpp", ["-fsanitize=signed-integer-overflow", "-fno-sanitize-recover=all"], []),
        ("audio-sdl", "tests/audio_sdl.cpp", [f"-I{stage / 'host'}", f"-I{ROOT / '.tools/native/include/SDL2'}"], []),
        ("audio-shutdown", "tests/audio_shutdown.cpp", [f"-I{stage / 'host'}", f"-I{ROOT / '.tools/native/include/SDL2'}"], []),
    ]:
        target = work / name
        command = ["clang++", "-std=c++20", "-O2", "-DPS2_GPU=1", f"-I{ROOT}", *runtime_flags, *extra,
                   str(ROOT / source), "-o", str(target), *libraries]
        bounded(command, cwd=native, env=environment, log=work / f"{name}-compile.log", timeout=60)
        if sys.platform == "darwin":
            bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(target)],
                    cwd=work, env=environment, log=work / f"{name}-sign.log", timeout=15)
        bounded([str(target), *arguments], cwd=work, env={**environment, "SDL_AUDIODRIVER": "dummy"},
                log=work / f"{name}-run.log", timeout=15)
        print((work / f"{name}-run.log").read_text(), end="")
    if sys.platform == "darwin":
        target = work / "window-lifecycle"
        command = ["clang++", "-std=c++20", "-O2", f"-I{stage / 'host'}",
                   f"-I{ROOT / '.tools/native/include/SDL2'}",
                   str(ROOT / "tests/window_lifecycle.mm"), "-o", str(target),
                   "-framework", "Cocoa"]
        bounded(command, cwd=native, env=environment, log=work / "lifecycle-compile.log", timeout=60)
        bounded([str(target)], cwd=work, env={**environment, "OBJC_DEBUG_MISSING_POOLS": "YES"},
                log=work / "lifecycle-run.log", timeout=10)
        diagnostic = (work / "lifecycle-run.log").read_text()
        if "MISSING POOLS" in diagnostic:
            raise RuntimeError(f"Unscoped AppKit temporary; log: {work / 'lifecycle-run.log'}")
        print(diagnostic, end="")
        target = work / "macos-pool"
        command = ["clang++", "-std=c++20", "-O2", "-pthread", f"-I{ROOT}",
                   str(ROOT / "tests/macos_autorelease.cpp"), "-o", str(target),
                   "-framework", "Foundation"]
        bounded(command, cwd=native, env=environment, log=work / "pool-compile.log", timeout=60)
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(target)],
                cwd=work, env=environment, log=work / "pool-sign.log", timeout=15)
        for label, arguments in [("scoped", []), ("control", ["--no-pool"])]:
            log = work / f"pool-{label}.log"
            bounded([str(target), *arguments], cwd=work,
                    env={**environment, "OBJC_DEBUG_MISSING_POOLS": "YES"}, log=log, timeout=10)
            diagnostic = log.read_text()
            if ("MISSING POOLS" in diagnostic) != (label == "control"):
                raise RuntimeError(f"Unexpected autorelease lifetime result; log: {log}")
        print((work / "pool-scoped.log").read_text(), end="")
    print(json.dumps({"work": str(work), "game_code_linked": False,
                      "gpu_required": args.gpu, "result": "passed"}))


if __name__ == "__main__":
    signal.signal(signal.SIGTERM, interrupted)
    main()
