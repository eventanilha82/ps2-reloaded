#!/usr/bin/env python3
"""Build an original EE fixture and compare every byte to its frozen reference."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import signal
import shlex
import struct
import subprocess
import sys
import time
import tomllib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from ee_fixture import fixture as ee_fixture, read_mailbox
from fpu_control_fixture import fixture as fpu_control_fixture
from fpu_div_fixture import fixture as fpu_div_fixture
from fpu_sqrt_fixture import fixture as fpu_sqrt_fixture
from fpu_rsqrt_flags_fixture import fixture as fpu_rsqrt_flags_fixture
from fpu_rsqrt_fixture import fixture as fpu_rsqrt_fixture
from vif_fixture import fixture as vif_fixture, expected_mailbox as vif_expected_mailbox
from synthetic import make_iso

GENERATORS = {"ee": ee_fixture, "fpu-control": fpu_control_fixture,
              "fpu-div": fpu_div_fixture, "fpu-sqrt": fpu_sqrt_fixture,
              "fpu-rsqrt-flags": fpu_rsqrt_flags_fixture, "fpu-rsqrt": fpu_rsqrt_fixture,
              "vif": vif_fixture}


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


def inject_link_failure(project, work, target, header_tamper=None, before_compile=False):
    """Wrap only this synthetic project's CMake at the external boundary."""
    tools = project / ".tools"
    if tools.is_symlink():
        tools.unlink()
        for source, destination, omitted in [
            (ROOT / ".tools", tools, "python"),
            (ROOT / ".tools/python", tools / "python", "bin"),
            (ROOT / ".tools/python/bin", tools / "python/bin", "cmake"),
        ]:
            destination.mkdir()
            for child in source.iterdir():
                if child.name != omitted:
                    (destination / child.name).symlink_to(child, target_is_directory=child.is_dir())
    else:
        if not (tools / "python/bin/cmake").resolve().is_relative_to(project.resolve()):
            raise RuntimeError("CMake control must remain inside its synthetic project")
    kind = "before-compile" if before_compile else "header-tamper" if header_tamper else "link-failure"
    trigger, consumed = work / (kind + "-once"), work / (kind + "-consumed")
    trigger.write_text("fail after the real target has linked\n")
    wrapper = tools / "python/bin/cmake"
    action = "    consumed.write_text('real link completed; failure injected\\n')\n    code = 17\n"
    if header_tamper:
        header, legacy = header_tamper
        action = ("    Path(" + repr(str(header)) + ").write_text(" + repr(legacy) + ")\n"
                  + "    consumed.write_text('late header replacement after successful real link\\n')\n")
    preflight = ""
    if before_compile:
        preflight = ("if args[:2] == ['--build', target] and trigger.exists():\n"
                     + "    trigger.unlink()\n    consumed.write_text('failure before compilation\\n')\n    sys.exit(17)\n")
    wrapper.write_text("#!/usr/bin/env python3\nfrom pathlib import Path\nimport subprocess, sys\n"
                       + "real = " + repr(str(ROOT / ".tools/python/bin/cmake")) + "\n"
                       + "target = " + repr(str(target)) + "\n"
                       + "trigger = Path(" + repr(str(trigger)) + ")\n"
                       + "consumed = Path(" + repr(str(consumed)) + ")\n"
                       + "args = sys.argv[1:]\n" + preflight + "code = subprocess.run([real, *args]).returncode\n"
                       + "if code == 0 and args[:2] == ['--build', target] and trigger.exists():\n"
                       + "    trigger.unlink()\n" + action
                       + "sys.exit(code)\n")
    wrapper.chmod(0o755)
    return consumed


def rsqrt_cache_story(receipt, project, work, cli, env, layout, expected):
    """A coherent legacy header, failed upgrade, retry and warm native cache."""
    stage = Path(receipt["runner"]).parents[2]
    header = stage / "runtime/include/ps2/generated.hpp"
    current = header.read_text()
    if hashlib.sha256(current.encode()).hexdigest() != "bf7e91f0115f6593761df47d309daf8286c2b958122ea110654d1cf5447997b0":
        raise RuntimeError("RSQRT cache control needs a header re-audit")
    legacy = current.replace('#include "ee_rsqrt.hpp"\n', '').replace(
        'const fp::Result r{ps2_reloaded_ee_rsqrt(a, b), (fp::flush(b) & fp::kAbs) == 0};',
        'const fp::Result r = fp::rsqrt(a, b);')
    if hashlib.sha256(legacy.encode()).hexdigest() != "49b64d28d7244bf75108ca5cdc2abdd885a65f2117cc118b894ae94245369636":
        raise RuntimeError("RSQRT legacy header does not reproduce qualified C25")
    header.write_text(legacy)
    generated = stage / "generated/eeprobe"
    source_hashes = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in generated.glob("*.cpp")}
    revision = (generated / "ee-generator.sha256").read_text()
    build_dir = Path(receipt["runner"]).parent
    build_env = dict(env, PATH=str(ROOT / ".tools/python/bin") + ":" + env["PATH"])
    bounded([str(ROOT / ".tools/python/bin/cmake"), "--build", str(build_dir),
             "--target", "ps2run", "--parallel", "4"], work, build_env, "rsqrt-legacy-build", 120)
    # Every header-dependent unit is rebuilt together; no old/new inline mix.
    receipt["executable_sha256"] = hashlib.sha256(Path(receipt["runner"]).read_bytes()).hexdigest()
    receipt.pop("aot_binding", None)  # Deliberately model a legacy C25 cache.
    receipt_path = project / ".work/ps2recomp/games/eeprobe/build.json"
    receipt_path.write_text(json.dumps(receipt, indent=2) + "\n")
    prior = set((project / ".work/ps2recomp/logs").glob("eeprobe-*.log"))
    bounded([*cli, "run", "eeprobe", "--headless", "--frames", "2", "--timeout", "30"],
            work, env, "rsqrt-legacy-run", 45)
    logs = list(set((project / ".work/ps2recomp/logs").glob("eeprobe-*.log")) - prior)
    if len(logs) != 1:
        raise RuntimeError("Expected one legacy RSQRT log")
    observed = read_mailbox(logs[0].read_text(), layout, 2)
    bad = [c["name"] for c in layout["cases"] if observed[c["offset"]:c["offset"] + 4] != expected[c["offset"]:c["offset"] + 4]]
    guards = bytearray(observed)
    for case in layout["cases"]:
        at = case["offset"]
        guards[at:at + 4] = expected[at:at + 4]
    if len(bad) != 14 or guards != expected:
        raise RuntimeError("Legacy control must fail exactly 14 numeric slots, retaining every other byte")
    card = Path(receipt["save_dir"]) / "card.ps2"
    # This CPU-only ELF never writes a card. Seed our private synthetic card
    # explicitly so the refresh story can verify persistence rather than absence.
    if not card.exists():
        card.parent.mkdir(parents=True, exist_ok=True)
        payload = bytearray(b"\xFF" * (8 * 1024 * 1024))
        marker = b"PS2R-C45-PERSISTENCE"
        payload[4096:4096 + len(marker)] = marker
        payload[-len(marker):] = marker
        card.write_bytes(payload)
    if b"PS2R-C45-PERSISTENCE" not in card.read_bytes():
        raise RuntimeError("Synthetic persistence card lacks its non-FF guard")
    card_sha = hashlib.sha256(card.read_bytes()).hexdigest()
    old_receipt = receipt_path.read_bytes()
    before_archive = hashlib.sha256((build_dir / "libps2game.a").read_bytes()).hexdigest()
    early = inject_link_failure(project, work, build_dir, before_compile=True)
    try:
        bounded([*cli, "refresh-runtime", "eeprobe"], work, env, "rsqrt-before-compile", 120)
    except RuntimeError:
        if not early.exists() or "Previous executable restored" not in (work / "rsqrt-before-compile.stderr").read_text():
            raise
    else:
        raise RuntimeError("Pre-compilation failure was not reported")
    if receipt_path.read_bytes() != old_receipt or hashlib.sha256((build_dir / "libps2game.a").read_bytes()).hexdigest() != before_archive:
        raise RuntimeError("Pre-compilation failure changed receipt/AOT")
    builder = ROOT / "target/debug/examples/build_gs_runner"
    if not builder.is_file():
        raise RuntimeError("Build the GS importer control first: scripts/cargo.sh build --locked -p ps2-reloaded --example build_gs_runner")
    try:
        bounded([str(builder), str(project), str(work / "unused-archive.tar.gz"), "eeprobe", str(project / ".work/ps2recomp")],
                work, env, "rsqrt-refuse-unbound-import", 30)
    except RuntimeError:
        if "AOT has no verified runtime binding" not in (work / "rsqrt-refuse-unbound-import.stderr").read_text():
            raise
    else:
        raise RuntimeError("GS import accepted legacy AOT with freshly staged headers")
    consumed = inject_link_failure(project, work, build_dir)
    try:
        bounded([*cli, "refresh-runtime", "eeprobe"], work, env, "rsqrt-refresh-failure", 120)
    except RuntimeError:
        if not consumed.exists() or "Previous executable restored" not in (work / "rsqrt-refresh-failure.stderr").read_text():
            raise
    else:
        raise RuntimeError("Injected RSQRT post-link failure was not reported")
    if receipt_path.read_bytes() != old_receipt or hashlib.sha256(Path(receipt["runner"]).read_bytes()).hexdigest() != receipt["executable_sha256"]:
        raise RuntimeError("RSQRT rollback did not preserve the previous runner and receipt")
    tamper = inject_link_failure(project, work, build_dir, header_tamper=(header, legacy))
    try:
        bounded([*cli, "refresh-runtime", "eeprobe"], work, env, "rsqrt-late-header", 120)
    except RuntimeError:
        reported = (work / "rsqrt-late-header.stderr").read_text()
        if not tamper.exists() or "Staged runtime header changed during build: generated.hpp" not in reported or "Previous executable restored" not in reported:
            raise
    else:
        raise RuntimeError("Late header replacement passed post-build verification")
    if receipt_path.read_bytes() != old_receipt or hashlib.sha256(Path(receipt["runner"]).read_bytes()).hexdigest() != receipt["executable_sha256"]:
        raise RuntimeError("Late-header rejection did not preserve runner/receipt")
    os.utime(receipt["runner"], None)
    if Path(receipt["runner"]).stat().st_mtime_ns < max(p.stat().st_mtime_ns for p in build_dir.rglob("*.o")):
        raise RuntimeError("Restored-output timestamp scenario was not established")
    receipt = json.loads(bounded([*cli, "refresh-runtime", "eeprobe"], work, env, "rsqrt-refresh-retry", 120))

    def objects():
        return {str(p): (p.stat().st_size, p.stat().st_mtime_ns) for p in build_dir.rglob("*.o")}

    compiled = objects()
    receipt = json.loads(bounded([*cli, "refresh-runtime", "eeprobe"], work, env, "rsqrt-refresh-warm", 120))
    if not compiled or objects() != compiled:
        raise RuntimeError("Warm RSQRT refresh unnecessarily rebuilt objects")
    if source_hashes != {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in generated.glob("*.cpp")} or (generated / "ee-generator.sha256").read_text() != revision:
        raise RuntimeError("Numeric helper refresh changed EE code generation")
    if hashlib.sha256(card.read_bytes()).hexdigest() != card_sha:
        raise RuntimeError("RSQRT refresh changed persistent card data")
    return receipt, {"legacy_header_sha256": hashlib.sha256(legacy.encode()).hexdigest(),
                     "legacy_numeric_differences": len(bad), "legacy_canaries_and_loop_counters_equal": True,
                     "post_link_failure_rollback_retry_verified": True, "warm_object_size_mtime_unchanged": True,
                     "late_header_tamper_detected_and_rolled_back": True,
                     "pre_compile_failure_keeps_AOT_and_GS_import_refuses_unbound_cache": True,
                     "warm_objects": len(compiled), "generated_EE_sources_unchanged": True,
                     "card_unchanged": True, "card_non_FF_guards": True, "flags_not_written": True}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", type=Path, default=ROOT / "target/debug/ps2-reloaded")
    parser.add_argument("--suite", choices=tuple(GENERATORS), default="ee")
    args = parser.parse_args()
    elf, layout = GENERATORS[args.suite]()
    reference = args.suite + "-reference.json"
    frozen = json.loads((ROOT / "tests/fixtures" / reference).read_text())
    if args.suite == "vif":
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        layout_equal = hashlib.sha256(canonical).hexdigest() == frozen["layout_canonical_sha256"]
        expected = vif_expected_mailbox(frozen, layout)
    else:
        layout_equal = layout == frozen["layout"]
        expected = struct.pack(f"<{len(frozen['mailbox_words'])}I", *(int(w, 16) for w in frozen["mailbox_words"]))
    if hashlib.sha256(elf).hexdigest() != frozen["elf_sha256"] or not layout_equal:
        raise RuntimeError("Fixture identity changed; an independent reference capture/review is required")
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
    vif_controls = None
    if args.suite == "vif":
        native = Path(receipt["runner"]).parent
        stage = native.parents[1]
        vif_patch = tomllib.loads((ROOT / "patches/ps2-web-recomp-vif.toml").read_text())["files"][0]
        original_vif = ROOT / "third_party/ps2-web-recomp/runtime/src/vif.cpp"
        staged_vif = stage / "runtime/src/vif.cpp"
        if (staged_vif.is_symlink() or staged_vif.stat().st_nlink != 1
                or hashlib.sha256(original_vif.read_bytes()).hexdigest() != vif_patch["before_sha256"]
                or hashlib.sha256(staged_vif.read_bytes()).hexdigest() != vif_patch["after_sha256"]):
            raise RuntimeError("VIF adaptation must be a verified private file with unchanged upstream")
        libraries = shlex.split(next(line.split("=", 1)[1] for line in (native / "build.ninja").read_text().splitlines()
                                    if line.startswith("  LINK_LIBRARIES =") and "libps2game.a" in line))
        libraries.remove("libps2game.a")
        libraries = [str(native / name) if name.endswith(".a") and not Path(name).is_absolute() else name
                     for name in libraries]
        helper = work / "vif-state-controls"
        bounded(["clang++", "-std=c++20", "-O2", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                 "-I", str(stage / "runtime/include"), "-I", str(stage / "runtime/src"),
                 str(ROOT / "tests/vif_state.cpp"), str(stage / "runtime/src/vif.cpp"), "-o", str(helper),
                 *libraries], work, env, "vif-state-build", 60)
        bounded([str(helper)], work, dict(env, ASAN_OPTIONS="detect_leaks=0"), "vif-state-run", 10)
        control_log = work / "vif-state-run.stderr"
        if "[vif-state] checks=84 failures=0;" not in control_log.read_text():
            raise RuntimeError("VIF state/role controls did not complete")
        vif_controls = {"checks": 84, "failures": 0, "private_staged_source_verified": True,
                        "source_sha256": vif_patch["after_sha256"], "log_sha256": hashlib.sha256(control_log.read_bytes()).hexdigest(),
                        "scope": "Packed mode invariance, pending-state roundtrip and deterministic role dispatch; no real threads/timing or new console observations."}
    cache_story = None
    if args.suite == "fpu-rsqrt":
        receipt, cache_story = rsqrt_cache_story(receipt, project, work, cli, env, layout, expected)
    if args.suite == "fpu-sqrt":
        stage = Path(receipt["runner"]).parents[2]
        generated = stage / "generated/eeprobe"
        # Model upgrading an existing cache using the preserved bootstrap
        # compiler, never editing generated game logic by hand.
        bounded([str(ROOT / ".work/native-tools/eerecomp"), receipt["elf"],
                 "--entries", str(stage / "games/eeprobe/entries.txt"),
                 "--out", str(generated)], work, env, "legacy-generate", 30)
        legacy = {p.name: p.read_bytes() for p in generated.glob("*.cpp")}
        if not any(b"fp::sqrt(" in data for data in legacy.values()):
            raise RuntimeError("Bootstrap compiler did not produce the legacy SQRT path")
        build_env = dict(env, PATH=str(ROOT / ".tools/python/bin") + ":" + env["PATH"])
        bounded([str(ROOT / ".tools/python/bin/cmake"), "--build",
                 str(Path(receipt["runner"]).parent), "--target", "ps2run", "--parallel", "4"],
                work, build_env, "legacy-build", 90)
        # This receipt belongs only to our synthetic cache. Record the actual
        # legacy executable we just built so the ordinary CLI can verify it.
        receipt["executable_sha256"] = hashlib.sha256(Path(receipt["runner"]).read_bytes()).hexdigest()
        receipt_path = project / ".work/ps2recomp/games/eeprobe/build.json"
        receipt_path.write_text(json.dumps(receipt, indent=2) + "\n")
        bounded([*cli, "run", "eeprobe", "--headless", "--frames", "2", "--timeout", "30"],
                work, env, "legacy-run", 45)
        legacy_logs = list((project / ".work/ps2recomp/logs").glob("eeprobe-*.log"))
        if len(legacy_logs) != 1:
            raise RuntimeError("Expected one legacy run log")
        legacy_mailbox = read_mailbox(legacy_logs[0].read_text(), layout, 2)
        if legacy_mailbox == expected:
            raise RuntimeError("The legacy executable did not reproduce the old SQRT behavior")
        (generated / "ee-generator.sha256").write_text("legacy-generator\n")
        consumed = inject_link_failure(project, work, Path(receipt["runner"]).parent)
        old_receipt = receipt_path.read_bytes()
        try:
            bounded([*cli, "refresh-runtime", "eeprobe"], work, env, "refresh-failure", 120)
        except RuntimeError:
            if not consumed.exists() or "Previous executable restored" not in (work / "refresh-failure.stderr").read_text():
                raise
        else:
            raise RuntimeError("The injected post-link failure was not reported")
        if receipt_path.read_bytes() != old_receipt or hashlib.sha256(
                Path(receipt["runner"]).read_bytes()).hexdigest() != receipt["executable_sha256"]:
            raise RuntimeError("Post-link failure did not restore the legacy runner and receipt")
        # A restored copy can have a new mtime (platform/copy-method dependent).
        # Exercise that valid state explicitly instead of relying on APFS.
        os.utime(receipt["runner"], None)
        restored_mtime = Path(receipt["runner"]).stat().st_mtime_ns
        if restored_mtime < max(p.stat().st_mtime_ns for p in Path(receipt["runner"]).parent.rglob("*.o")):
            raise RuntimeError("Restored-output timestamp scenario was not established")
        receipt = json.loads(bounded([*cli, "refresh-runtime", "eeprobe"],
                                     work, env, "refresh-generator", 120))
        current = {p.name: p.read_bytes() for p in generated.glob("*.cpp")}
        if current == legacy or not any(b"fpu_sqrt(" in data for data in current.values()):
            raise RuntimeError("Refresh did not regenerate the legacy SQRT path")

        def objects():
            return {str(p): (p.stat().st_size, p.stat().st_mtime_ns)
                    for p in Path(receipt["runner"]).parent.rglob("*.o")}

        compiled = objects()
        sources = {p.name: p.stat().st_mtime_ns for p in generated.glob("*.cpp")}
        revision = (generated / "ee-generator.sha256").read_text()
        receipt = json.loads(bounded([*cli, "refresh-runtime", "eeprobe"],
                                     work, env, "refresh-warm", 120))
        if not compiled or objects() != compiled or sources != {
                p.name: p.stat().st_mtime_ns for p in generated.glob("*.cpp")}:
            raise RuntimeError("Warm refresh unnecessarily recompiled the fixture")
        if (generated / "ee-generator.sha256").read_text() != revision:
            raise RuntimeError("Generator revision is unstable")
        cache_story = {"legacy_to_current_regenerated": True,
                       "legacy_mailbox_sha256": hashlib.sha256(legacy_mailbox).hexdigest(),
                       "post_link_failure_and_rollback_verified": True,
                       "fresh_restored_output_timestamp_exercised": True,
                       "warm_object_size_mtime_unchanged": True,
                       "warm_objects": len(compiled), "generator_revision": revision}
    prior_logs = set((project / ".work/ps2recomp/logs").glob("eeprobe-*.log"))
    bounded([*cli, "run", "eeprobe", "--headless", "--frames", "2", "--timeout", "30"],
            work, env, "run", 45)
    logs = list(set((project / ".work/ps2recomp/logs").glob("eeprobe-*.log")) - prior_logs)
    if len(logs) != 1:
        raise RuntimeError("Expected one owned native run log")
    text = logs[0].read_text()
    if args.suite == "vif" and hashlib.sha256(original_vif.read_bytes()).hexdigest() != vif_patch["before_sha256"]:
        raise RuntimeError("Upstream VIF source changed during the native gate")
    actual = read_mailbox(text, layout, 2)
    mismatches = []
    for case in layout["cases"]:
        at = case["offset"]
        width = max(16, case.get("bytes_written", 16))
        if actual[at:at + width] != expected[at:at + width]:
            mismatches.append({"case": case["name"], "actual": actual[at:at + width].hex(),
                               "reference": expected[at:at + width].hex()})
    result = {"suite": args.suite, "fixture_sha256": frozen["elf_sha256"], "iso_sha256": iso_sha,
              "cache_story": cache_story, "vif_controls": vif_controls,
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
