#!/usr/bin/env python3
"""Build an original EE fixture and compare every byte to its frozen reference."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import signal
import shlex
import shutil
import struct
import subprocess
import sys
import time
import tomllib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from ee_fixture import fixture as ee_fixture, read_mailbox
from dma_chcr_fixture import fixture as dma_chcr_fixture
from ipu_dma_fixture import fixture as ipu_dma_fixture
from ipu_fifo_fixture import command_data_fixture as ipu_command_data_fixture
from ipu_fifo_fixture import fixture as ipu_fifo_fixture
from cpcond_fixture import fixture as cpcond_fixture
from fpu_control_fixture import fixture as fpu_control_fixture
from fpu_flags_fixture import fixture as fpu_flags_fixture
from fpu_status_fixture import fixture as fpu_status_fixture
from fpu_div_fixture import fixture as fpu_div_fixture
from fpu_sqrt_fixture import fixture as fpu_sqrt_fixture
from fpu_minmax_fixture import fixture as fpu_minmax_fixture, expected_mailbox as minmax_expected_mailbox
from fpu_mul_fixture import fixture as fpu_mul_fixture, expected_mailbox as mul_expected_mailbox
from fpu_accumulator_fixture import fixture as accumulator_fixture, expected_mailbox as accumulator_expected_mailbox
from fpu_rsqrt_flags_fixture import fixture as fpu_rsqrt_flags_fixture
from fpu_rsqrt_fixture import fixture as fpu_rsqrt_fixture
from fpu_divunit_fixture import fixture as fpu_divunit_fixture, expected_mailbox as divunit_expected_mailbox
from vif_fixture import fixture as vif_fixture, expected_mailbox as vif_expected_mailbox
from vif_partial_fixture import fixture as vif_partial_fixture, expected_mailbox as vif_partial_expected_mailbox
from vif_stream_fixture import fixture as vif_stream_fixture, expected_mailbox as vif_stream_expected_mailbox
from vif_stop_fixture import fixture as vif_stop_fixture, expected_mailbox as vif_stop_expected_mailbox
from vif_error_fixture import fixture as vif_error_fixture, expected_mailbox as vif_error_expected_mailbox
from vif_formats_fixture import fixture as vif_formats_fixture, expected_mailbox as vif_formats_expected_mailbox
from vif_pointer_fixture import fixture as vif_pointer_fixture, expected_mailbox as vif_pointer_expected_mailbox
from vif_irq_fixture import fixture as vif_irq_fixture, expected_mailbox as vif_irq_expected_mailbox
from vif_mfifo_fixture import fixture as vif_mfifo_fixture
from vif_mfifo_fixture import indirect_fixture as vif_mfifo_indirect_fixture
from vif_mfifo_irq_fixture import fixture as vif_mfifo_irq_fixture
from vif_tag_fixture import fixture as vif_tag_fixture
from vif_tag_fixture import packed_fixture as vif_tag_packed_fixture
from vu_clip_fixture import fixture as vu_clip_fixture, expected_mailbox as vu_clip_expected_mailbox
from vu_fdiv_fixture import fixture as vu_fdiv_fixture, expected_mailbox as vu_fdiv_expected_mailbox
from vu_efu_fixture import fixture as vu_efu_fixture, expected_mailbox as vu_efu_expected_mailbox
from vu_flags_fixture import JUMP_TARGET, fixture as vu_flags_fixture, expected_mailbox as vu_flags_expected_mailbox
from vu_p_timing_fixture import (
    DYNAMIC_LAUNCHES, fixture as vu_p_fixture, expected_mailbox as vu_p_expected_mailbox,
)
from synthetic import make_iso

GENERATORS = {"ee": ee_fixture, "cpcond": cpcond_fixture, "fpu-control": fpu_control_fixture, "fpu-flags": fpu_flags_fixture, "fpu-status": fpu_status_fixture,
              "fpu-div": fpu_div_fixture, "fpu-sqrt": fpu_sqrt_fixture,
              "fpu-minmax": fpu_minmax_fixture, "fpu-mul": fpu_mul_fixture,
              "fpu-accumulator": accumulator_fixture,
              "fpu-rsqrt-flags": fpu_rsqrt_flags_fixture, "fpu-rsqrt": fpu_rsqrt_fixture,
              "vif": vif_fixture, "vif-partial": vif_partial_fixture,
              "vif-stream": vif_stream_fixture, "vif-stop": vif_stop_fixture, "vif-error": vif_error_fixture,
              "vif-formats": vif_formats_fixture,
              "vif-pointer": vif_pointer_fixture,
              "vif-irq": vif_irq_fixture, "vif-tag": vif_tag_fixture, "vif-tag-packed": vif_tag_packed_fixture,
              "vif-mfifo": vif_mfifo_fixture, "vif-mfifo-irq": vif_mfifo_irq_fixture,
              "vif-mfifo-indirect": vif_mfifo_indirect_fixture,
              "vu-clip": vu_clip_fixture, "vu-fdiv": vu_fdiv_fixture, "vu-efu": vu_efu_fixture,
              "vu-flags": vu_flags_fixture, "vu-p-timing": vu_p_fixture,
              "dma-chcr": dma_chcr_fixture,
              "ipu-dma": ipu_dma_fixture,
              "ipu-fifo": ipu_fifo_fixture,
              "ipu-command-data": ipu_command_data_fixture,
              "fpu-divunit": fpu_divunit_fixture}
MAILBOX_EXPANDERS = {
    "vif": vif_expected_mailbox, "vif-partial": vif_partial_expected_mailbox,
    "vif-stream": vif_stream_expected_mailbox, "vif-stop": vif_stop_expected_mailbox,
    "vif-error": vif_error_expected_mailbox,
    "vif-formats": vif_formats_expected_mailbox,
    "vif-pointer": vif_pointer_expected_mailbox,
    "vif-irq": vif_irq_expected_mailbox,
    "vu-clip": vu_clip_expected_mailbox, "vu-fdiv": vu_fdiv_expected_mailbox,
    "vu-efu": vu_efu_expected_mailbox, "vu-flags": vu_flags_expected_mailbox, "vu-p-timing": vu_p_expected_mailbox,
    "fpu-divunit": divunit_expected_mailbox, "fpu-minmax": minmax_expected_mailbox,
    "fpu-mul": mul_expected_mailbox, "fpu-accumulator": accumulator_expected_mailbox,
}
VU_DISPATCH_CASES = {
    "vu-clip": (16, 16, {"published_vu0_values": 28, "projected_vu1_values": 28}),
    "vu-fdiv": (28, 28, {"published_vu0_values": 1284, "projected_vu1_values": 1284}),
    "vu-efu": (208, 208, {"published_vu1_values": 208}),
    "vu-flags": (7, 13, {"flag_sequences": 5}),
    "vu-p-timing": (9, DYNAMIC_LAUNCHES + 7, {"timing_sequences": 7}),
    "vif-pointer": (2, 13, {"pointer_sequences": 10}),
}
VU_MISSING_TARGETS = {"vu-flags": (JUMP_TARGET * 8, 1), "vu-p-timing": (0x80, DYNAMIC_LAUNCHES)}


def bounded(command, directory, env, name, timeout, *, cwd=ROOT, expected_exit=0):
    with (directory / f"{name}.stdout").open("wb") as out, (directory / f"{name}.stderr").open("wb") as err:
        child = subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.DEVNULL,
                                 stdout=out, stderr=err, start_new_session=True)
        try:
            (directory / f"{name}-process.json").write_text(json.dumps(
                {"pid": child.pid, "command": command}, indent=2) + "\n")
            child.wait(timeout=timeout)
        finally:
            # Cooperate with the CLI's separate child groups, then bound every
            # escalation and observe the original group even if its leader exited.
            forced = False
            def group_exists():
                try:
                    os.killpg(child.pid, 0)
                except ProcessLookupError:
                    return False
                return True
            for requested_signal, grace in ((signal.SIGINT, 3), (signal.SIGTERM, 3), (signal.SIGKILL, 3)):
                if child.poll() is not None and not group_exists():
                    break
                forced |= requested_signal == signal.SIGKILL
                try:
                    os.killpg(child.pid, requested_signal)
                except ProcessLookupError:
                    pass
                deadline = time.monotonic() + grace
                while time.monotonic() < deadline:
                    if child.poll() is not None and not group_exists():
                        break
                    time.sleep(0.02)
            reaped = child.poll() is not None
            absent = not group_exists()
            record = {"pid": child.pid, "pgid": child.pid, "command": command,
                      "exit": child.returncode, "reaped": reaped, "group_absent": absent,
                      "forced_kill": forced, "expected_exit": expected_exit}
            (directory / f"{name}-process.json").write_text(json.dumps(record, indent=2) + "\n")
            if not reaped or not absent:
                raise RuntimeError(f"Process cleanup incomplete for PID/PGID {child.pid}; logs: {directory}")

    if child.returncode != expected_exit:
        raise RuntimeError(f"{name} exited {child.returncode}; logs: {directory}")
    return (directory / f"{name}.stdout").read_text()


def kernel_thread_controls(receipt, work, env):
    """Own host-state schema tests; separate from the independent EE mailbox."""
    native = Path(receipt["runner"]).parent
    stage = native.parents[1]
    patch = tomllib.loads((ROOT / "patches/ps2-web-recomp-thread-state.toml").read_text())["files"][0]
    source = stage / "runtime/src/kernel.cpp"
    policy = stage / "runtime/src/state_format.hpp"
    upstream = ROOT / "third_party/ps2-web-recomp/runtime/src/kernel.cpp"
    if (source.is_symlink() or source.stat().st_nlink != 1
            or hashlib.sha256(upstream.read_bytes()).hexdigest() != patch["before_sha256"]
            or hashlib.sha256(source.read_bytes()).hexdigest() != patch["after_sha256"]
            or policy.read_bytes() != (ROOT / "native/state_format.hpp").read_bytes()):
        raise RuntimeError("Thread state must use the verified private codec and current family policy")
    libraries = shlex.split(next(line.split("=", 1)[1] for line in (native / "build.ninja").read_text().splitlines()
                                if line.startswith("  LINK_LIBRARIES =") and "libps2game.a" in line))
    libraries.remove("libps2game.a")
    libraries = [str(native / name) if name.endswith(".a") and not Path(name).is_absolute() else name
                 for name in libraries]
    helper = work / "kernel-thread-controls"
    bounded(["clang++", "-std=c++20", "-O2", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
             "-I", str(stage / "runtime/include"), "-I", str(stage / "runtime/src"),
             str(ROOT / "tests/kernel_thread_state.cpp"), "-o", str(helper), *libraries],
            work, env, "kernel-thread-build", 60)
    controls = json.loads(bounded([str(helper)], work, dict(env, ASAN_OPTIONS="detect_leaks=0"),
                                  "kernel-thread-run", 15))
    if controls["failures"] or controls["checks"] < 10000 or controls["payload_bytes"] != 760:
        raise RuntimeError("Thread wire-format controls did not complete")
    matrices = [
        ("normal", [], 44, [2, 3, 4, 5, 6, 7, 14, 24, 34, 44]),
        ("wgpu", ["-DPS2_RELOADED_GS_HW=1"], 45, [10, 11, 15, 25, 35, 45]),
        ("metal-web", ["-DPS2_RELOADED_GS_HW=1", "-DPS2_RELOADED_GS_METAL=1"], 46, [12, 16, 26, 36, 46]),
        ("metal-pcsx2", ["-DPS2_RELOADED_GS_HW=1", "-DPS2_RELOADED_GS_METAL=1", "-DPS2_RELOADED_SPU2_PCSX2=1"], 47, [13, 17, 27, 37, 47]),
    ]
    formats = {}
    for name, flags, current, readable in matrices:
        binary = work / ("state-formats-" + name)
        bounded(["clang++", "-std=c++20", "-O2", "-I", str(stage / "runtime/src"), *flags,
                 str(ROOT / "tests/state_formats.cpp"), "-o", str(binary)],
                work, env, name + "-format-build", 30)
        actual = json.loads(bounded([str(binary)], work, env, name + "-format-run", 5))
        if actual != {"current": current, "accepted": readable}:
            raise RuntimeError("Snapshot family gate differs: " + name)
        formats[name] = actual
    return {**controls, "formats": formats, "source_sha256": patch["after_sha256"],
            "policy_sha256": hashlib.sha256(policy.read_bytes()).hexdigest(),
            "scope": "Own Thread schema, all-byte truncations, invalid wait, legacy POD readers and actual four-family gate. ASan/UBSan instrument this helper and included kernel; other archive objects retain their normal build. No guest, scheduler, whole-state portability or campaign acceptance."}


def ipu_fifo_controls(receipt, work, env):
    stage = Path(receipt["runner"]).parent.parents[1] / "runtime"
    upstream = ROOT / "third_party/ps2-web-recomp/runtime/src/ipu/ipu.cpp"
    staged = stage / "src/ipu/ipu.cpp"
    recipe = ROOT / "patches/ps2-web-recomp-ipu-fifo.toml"
    patch, = tomllib.loads(recipe.read_text())["files"]
    for source, key in ((upstream, "before_sha256"), (staged, "after_sha256")):
        if hashlib.sha256(source.read_bytes()).hexdigest() != patch[key]:
            raise RuntimeError("IPU FIFO control source differs from its audited preimage or staged result")
    toolchain = ["clang++", "-std=c++20", "-O1", "-g", "-fsanitize=address,undefined",
                 "-fno-sanitize-recover=all", "-I", str(stage / "src"), "-I", str(stage / "include"),
                 str(ROOT / "tests/ipu_fifo_state.cpp")]
    legacy = work / "ipu-vblank-phase.state"
    controls_env = dict(env, ASAN_OPTIONS="detect_leaks=0")
    for label, source, options in (("ipu-legacy", upstream, ["--write-legacy", str(legacy)]),
                                   ("ipu-current", staged, [str(legacy)])):
        binary = work / label
        bounded([*toolchain, str(source), "-o", str(binary)], work, env, label + "-build", 60)
        output = bounded([str(binary), *options], work, controls_env, label + "-run", 10)
    controls = json.loads(output)
    expected = {name: True for name in ("pending_boundary_roundtrip", "partial_roundtrip",
                                        "legacy_pending_restore", "invalid_prefetch_rejected",
                                        "command_latch_roundtrip")}
    if controls != expected:
        raise RuntimeError("IPU snapshot controls did not complete")
    return {**controls, "legacy_sha256": hashlib.sha256(legacy.read_bytes()).hexdigest(),
            "runtime_source_sha256": patch["after_sha256"]}


def accumulator_controls(receipt, work, env):
    """Actual CPU/thread codecs and fresh-process persistence, beyond numeric rows."""
    native = Path(receipt["runner"]).parent
    stage = native.parents[1]
    recipes = (("system.cpp", ("system", "compute-system")), ("kernel.cpp", ("thread-state",)))
    for name, layers in recipes:
        source = stage / "runtime/src" / name
        original = ROOT / "third_party/ps2-web-recomp/runtime/src" / name
        expected = hashlib.sha256(original.read_bytes()).hexdigest()
        for layer in layers:
            recipe = ROOT / f"patches/ps2-web-recomp-{layer}.toml"
            patch = next(row for row in tomllib.loads(recipe.read_text())["files"] if row["path"] == name)
            if patch["before_sha256"] != expected:
                raise RuntimeError(f"Accumulator controls require the audited {name} recipe chain: {layer}")
            expected = patch["after_sha256"]
        if (source.is_symlink() or source.stat().st_nlink != 1
                or hashlib.sha256(source.read_bytes()).hexdigest() != expected):
            raise RuntimeError(f"Accumulator controls require the audited staged {name}")
    libraries = shlex.split(next(line.split("=", 1)[1] for line in (native / "build.ninja").read_text().splitlines()
                                if line.startswith("  LINK_LIBRARIES =") and "libps2game.a" in line))
    libraries.remove("libps2game.a")
    libraries = [str(native / name) if name.endswith(".a") and not Path(name).is_absolute() else name
                 for name in libraries]
    inputs = [Path(receipt["runner"]), native / "build.ninja", ROOT / "tests/ee_accumulator.cpp",
              stage / "runtime/src/system.cpp", stage / "runtime/src/kernel.cpp",
              stage / "runtime/src/ee_rsqrt.cpp", stage / "runtime/src/state_format.hpp",
              *(Path(name) for name in libraries if Path(name).is_absolute() and Path(name).is_file())]
    protected = {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in inputs}
    helper = work / "accumulator-controls"
    bounded(["clang++", "-std=c++20", "-O2", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
             "-I", str(stage / "runtime/include"), "-I", str(stage / "runtime/src"),
             str(ROOT / "tests/ee_accumulator.cpp"), "-o", str(helper), *libraries],
            work, env, "accumulator-build", 90)
    if sys.platform == "darwin":
        bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(helper)], work, env, "accumulator-sign", 15)
        bounded(["/usr/bin/codesign", "--verify", "--strict", str(helper)], work, env, "accumulator-verify", 15)
    environment = dict(env, ASAN_OPTIONS="detect_leaks=0")
    def run(name, *arguments, expected_exit=0):
        return json.loads(bounded([str(helper), *map(str, arguments)], work, environment,
                                  "accumulator-" + name, 20, expected_exit=expected_exit))
    controls = run("semantic")
    # CPU and thread codecs exercise 25 checks per format from v24 to v53,
    # plus 106 primitive, arithmetic-status and legacy codec checks.
    if controls != {"checks": 856, "failures": 0, "legacy_CPU_bytes": 1440,
                    "legacy_Thread_bytes": 768, "new_thread_payload_bytes": 760}:
        raise RuntimeError(f"Unexpected accumulator semantic controls {controls!r}")
    records = {}
    for name, option in (("current", "--write"), ("legacy", "--write-legacy")):
        path = work / ("accumulator-" + name + ".bin")
        write = run(name + "-write", option, path)
        read = run(name + "-read", "--read", path)
        values = tuple(read[k] for k in ("active_msub", "thread_A_msub", "thread_B_msub"))
        expected_values = (0, 0, 0) if name == "legacy" else (0x7FFFFFFF, 0x7FFFFFFF, 0)
        if read["failures"] or read["legacy"] != (name == "legacy") or values != expected_values:
            raise RuntimeError("Fresh-process accumulator component persistence failed")
        records[name] = {"write": write, "read": read, "bytes": path.stat().st_size,
                         "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
    if records["current"]["bytes"] != records["legacy"]["bytes"] + 8:
        raise RuntimeError("Two explicit thread history fields must add exactly eight bytes")
    raw = (work / "accumulator-current.bin").read_bytes()
    negative = {}
    for name, offset in (("CPU", 8 + 696), ("thread", 8 + 1440 + 16 + 756)):
        if struct.unpack_from("<I", raw, offset)[0] != 1:
            raise RuntimeError("Expected actual overflow history before the negative control")
        changed = bytearray(raw)
        struct.pack_into("<I", changed, offset, 0)
        path = work / ("accumulator-dropped-" + name + ".bin")
        path.write_bytes(changed)
        actual = run("dropped-" + name, "--read", path, expected_exit=1)
        values = tuple(actual[k] for k in ("active_msub", "thread_A_msub", "thread_B_msub"))
        expected_values = (0, 0x7FFFFFFF, 0) if name == "CPU" else (0x7FFFFFFF, 0, 0)
        if (not actual["failures"] or actual["legacy"] or values != expected_values
                or sum(a != b for a, b in zip(raw, changed)) != 1):
            raise RuntimeError("A lost valid history flag must fail by its numeric consequence")
        negative[name] = actual
    if any(hashlib.sha256(Path(p).read_bytes()).hexdigest() != h for p, h in protected.items()):
        raise RuntimeError("Accumulator controls changed a protected link input")
    return {"semantic": controls, "fresh_process_component_records": records,
            "dropped_history_negative_controls": negative, "protected_inputs_unchanged": True,
            "scope": "Own CPU/thread component records and semantic histories; ASan/UBSan cover the harness and included system/kernel sources. Other linked objects retain normal builds. Separate from full-machine snapshots, physical-console, flags, timing or game qualification."}


def vu_execution_controls(receipt, work, env, layout, expected, program_count, fast_calls, *,
                          sample=False, missing_target=None):
    """Prove native VU1 dispatch over unchanged AOT/host inputs, without a window."""
    native = Path(receipt["runner"]).parent
    stage = native.parents[1]
    lines = (native / "build.ninja").read_text().splitlines()
    targets = [i for i, line in enumerate(lines) if line.startswith("build ps2run:")]
    if len(targets) != 1:
        raise RuntimeError("VU controls require one audited Ninja ps2run link target")
    at = targets[0]
    rule = shlex.split(lines[at].split(":", 1)[1])
    objects = [str(native / name) for name in rule[1:rule.index("|")]]
    fields = {}
    for line in lines[at + 1:]:
        if not line.startswith("  "):
            break
        key, value = line.strip().split(" = ", 1)
        fields[key] = value
    if any("$" in value for value in [*objects, *fields.values()]):
        raise RuntimeError("Ninja variables/escaped paths need a VU link-control re-audit")
    libraries = [str(native / name) if name.endswith(".a") and not Path(name).is_absolute() else name
                 for name in shlex.split(fields["LINK_LIBRARIES"])]
    compiler = next(line.split("=", 1)[1] for line in (native / "CMakeCache.txt").read_text().splitlines()
                    if line.startswith("CMAKE_CXX_COMPILER:"))
    inputs = [Path(receipt["runner"]), native / "build.ninja", *map(Path, objects),
              *(Path(name) for name in libraries if name.endswith((".a", ".dylib", ".tbd")))]
    cold = {path.name: hashlib.sha256(path.read_bytes()).hexdigest()
            for path in (stage / "games/eeprobe/vu1").glob("*.bin")}
    if len(cold) != program_count:
        raise RuntimeError(f"Expected {program_count} programs in cold VU1 discovery")
    variants = [
        ("registered", [], []),
        ("empty", ["-DPS2_TEST_EMPTY_VU_REGISTRY"], []),
    ]
    if missing_target:
        address, missing_calls = missing_target
        target, = (name for name in cold if name.endswith(f"_{address:04X}.bin"))
        removed = {target: cold[target]}
        key = target.split("_", 1)[0]
        original = stage / "generated/eeprobe/vu1_table.cpp"
        inputs.append(original)
        table = original.read_text()
        entry = f"    {{0x{key}ull, vu1_{key}}},\n"
        count = f"register_programs(gen::kVuPrograms, {program_count}u)"
        if table.count(entry) != 1 or table.count(count) != 1:
            raise RuntimeError("VU control requires a unique generated JR target")
        filtered = work / "vu-table-without-target.cpp"
        filtered.write_text(table.replace(entry, "").replace(count, count.replace(
            f"{program_count}u", f"{program_count - 1}u",
        )))
        table_object = work / "vu-table-without-target.o"
        bounded([compiler, "-std=c++20", "-O2", "-I", str(stage / "runtime/include"),
                 "-c", str(filtered), "-o", str(table_object)],
                work, env, "vu-registry-without-target-compile", 30)
        variants.append(("without-target", [], [str(table_object)]))
    hashes = {str(path): hashlib.sha256(path.read_bytes()).hexdigest() for path in inputs}
    runners = {}
    for name, definitions, extra_objects in variants:
        obj, runner = work / f"vu-{name}.o", work / f"vu-{name}"
        bounded([compiler, "-std=c++20", "-O2", *definitions, "-I", str(stage / "runtime/include"),
                 "-c", str(ROOT / "tests/vu_execution.cpp"), "-o", str(obj)],
                work, env, f"vu-{name}-compile", 30)
        bounded([compiler, *shlex.split(fields["FLAGS"]), *shlex.split(fields.get("LINK_FLAGS", "")),
                 *objects, str(obj), *extra_objects, "-o", str(runner), *libraries],
                work, env, f"vu-{name}-link", 60)
        if sys.platform == "darwin":
            bounded(["/usr/bin/codesign", "--force", "--sign", "-", str(runner)], work, env, f"vu-{name}-sign", 15)
            bounded(["/usr/bin/codesign", "--verify", "--strict", str(runner)], work, env, f"vu-{name}-verify", 15)
        runners[name] = runner
    modes = [
        ("aot", "registered", {}, 0, {}),
        ("fast", "registered", {"PS2_VU_INTERPRET": "1"}, fast_calls, {}),
        ("exact", "registered", {"PS2_VU_EXACT": "1"}, 0, {}),
        ("no-registration", "empty", {}, fast_calls, cold),
        ("no-registration-exact", "empty", {"PS2_VU_EXACT": "1"}, 0, {}),
    ]
    if sample:
        modes.append(("sample", "registered", {"PS2_VU_CHECK": "1"}, 0, {}))
    if missing_target:
        modes.append(("missing-target", "without-target", {}, missing_calls, removed))
    results = []
    for name, binary, extra, count, recorded in modes:
        records = work / f"vu-{name}-records"
        records.mkdir()
        # The direct host entry point is headless unless --window is supplied.
        run_env = dict(env, **extra, PS2_VU_RECORD=str(records), PS2_VU_JIT="0")
        bounded([str(runners[binary]), receipt["elf"], "--disc", receipt["source"],
                 "--memcard", str(work / f"vu-{name}-card.ps2"), "--frames", "2"],
                work, run_env, f"vu-{name}-run", 30)
        log = work / f"vu-{name}-run.stderr"
        text = (work / f"vu-{name}-run.stdout").read_text() + log.read_text()
        actual = read_mailbox(text, layout, 2)
        reports = [line for line in text.splitlines() if line.startswith("[vu-oracle]")]
        captured = {path.name: hashlib.sha256(path.read_bytes()).hexdigest() for path in records.glob("*.bin")}
        result = {"mode": name, "mailbox_equal": actual == expected,
                  "mailbox_sha256": hashlib.sha256(actual).hexdigest(), "fast_interpreted_calls": count,
                  "counter_verified": reports == [f"[vu-oracle] fast_interpreted_calls={count}"],
                  "missing_programs": len(captured), "recordings_match_cold_discovery": captured == recorded,
                  "stop": next(line for line in text.splitlines() if "[ee] stopped after" in line),
                  "stderr_sha256": hashlib.sha256(log.read_bytes()).hexdigest()}
        results.append(result)
        (work / "vu-controls.json").write_text(json.dumps(results, indent=2) + "\n")
        if (not result["mailbox_equal"] or not result["counter_verified"]
                or not result["recordings_match_cold_discovery"]):
            raise RuntimeError(f"VU {name} path/output control failed; preserved evidence: {work}")
        if name == "sample":
            summaries = [line for line in text.splitlines() if line.startswith("[vu-check-summary]")]
            if summaries != ["[vu-check-summary] sampled 1 calls, 0 mismatches"]:
                raise RuntimeError(f"VU diagnostic path was not sampled cleanly: {work}")
            result["sample_verified"] = True
    if any(hashlib.sha256(Path(path).read_bytes()).hexdigest() != digest for path, digest in hashes.items()):
        raise RuntimeError("VU controls changed an original link input")
    return {"modes": results, "original_link_inputs_unchanged": True, "cold_programs": len(cold)}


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
    """Legacy RSQRT numeric control, failed upgrade, retry and warm cache."""
    stage = Path(receipt["runner"]).parents[2]
    header = stage / "runtime/include/ps2/generated.hpp"
    recipe = tomllib.loads((ROOT / "patches/ps2-web-recomp-fpu-arithmetic.toml").read_text())
    header_patch = next(item for item in recipe["files"] if item["path"] == header.name)
    if header.is_symlink() or header.stat().st_nlink != 1:
        raise RuntimeError("RSQRT cache control requires the current private staged header")
    current_bytes = header.read_bytes()
    current_sha256 = hashlib.sha256(current_bytes).hexdigest()
    if current_sha256 != header_patch["after_sha256"]:
        raise RuntimeError("RSQRT cache control staged header differs from the current recipe")
    current = current_bytes.decode("utf-8")
    # Revert only the numeric result, retaining the current I/D calculation.
    result = 'const fp::Result r{ps2_reloaded_ee_rsqrt(a, b), (fp::flush(b) & fp::kAbs) == 0};'
    if current.count(result) != 1:
        raise RuntimeError("RSQRT numeric control no longer matches its staged call site")
    legacy = current.replace(
        result, 'const fp::Result r{fp::rsqrt(a, b).value, (fp::flush(b) & fp::kAbs) == 0};', 1)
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
    return receipt, {"current_header_sha256": current_sha256,
                     "legacy_header_sha256": hashlib.sha256(legacy.encode()).hexdigest(),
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
    parser.add_argument("--keep-project", action="store_true",
                        help="Keep the generated synthetic project after a successful run")
    args = parser.parse_args()
    elf, layout = GENERATORS[args.suite]()
    reference = args.suite + "-reference.json"
    frozen = json.loads((ROOT / "tests/fixtures" / reference).read_text())
    if args.suite in MAILBOX_EXPANDERS:
        canonical = json.dumps(layout, sort_keys=True, separators=(",", ":")).encode()
        layout_equal = hashlib.sha256(canonical).hexdigest() == frozen["layout_canonical_sha256"]
        expected = MAILBOX_EXPANDERS[args.suite](frozen, layout)
    else:
        layout_equal = layout == frozen["layout"]
        expected = struct.pack(f"<{len(frozen['mailbox_words'])}I", *(int(w, 16) for w in frozen["mailbox_words"]))
    if hashlib.sha256(elf).hexdigest() != frozen["elf_sha256"] or not layout_equal:
        raise RuntimeError("Fixture identity changed; an independent reference capture/review is required")
    if len(expected) != layout["bytes"] or hashlib.sha256(expected).hexdigest() != frozen["mailbox_sha256"]:
        raise RuntimeError("Frozen mailbox identity differs")

    work = ROOT / ".work/ee-differential" / str(time.time_ns())
    work.mkdir(parents=True)
    project = work / "project"
    project.mkdir()
    for name in ("games", "third_party", ".work"):
        (project / name).mkdir()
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
    for name in ("home", "cache"):
        (work / name).mkdir()
    env.update(HOME=str(work / "home"), XDG_CACHE_HOME=str(work / "cache"))
    cli = [str(args.cli.resolve()), "--project", str(project)]
    receipt = json.loads(bounded([*cli, "build", str(iso), "--frames", "2", "--rounds", "3"],
                                 work, env, "build", 300))
    if receipt["elf_sha256"] != frozen["elf_sha256"] or receipt["iso_sha256"] != iso_sha:
        raise RuntimeError("Build receipt input identity differs")
    kernel_controls = kernel_thread_controls(receipt, work, env) if args.suite == "ee" else None
    vu_controls = None
    if args.suite in VU_DISPATCH_CASES:
        program_count, fast_calls, observations = VU_DISPATCH_CASES[args.suite]
        vu_controls = vu_execution_controls(
            receipt, work, env, layout, expected, program_count, fast_calls,
            sample=args.suite == "vu-p-timing", missing_target=VU_MISSING_TARGETS.get(args.suite),
        )
        vu_controls.update(observations)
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
        vif_patch, mfifo_patch = (
            next(row for row in tomllib.loads((ROOT / recipe).read_text())["files"] if row["path"] == "vif.cpp")
            for recipe in ("patches/ps2-web-recomp-vif.toml", "patches/ps2-web-recomp-dmac-mfifo.toml")
        )
        original_vif = ROOT / "third_party/ps2-web-recomp/runtime/src/vif.cpp"
        staged_vif = stage / "runtime/src/vif.cpp"
        if (vif_patch["after_sha256"] != mfifo_patch["before_sha256"]
                or staged_vif.is_symlink() or staged_vif.stat().st_nlink != 1
                or hashlib.sha256(original_vif.read_bytes()).hexdigest() != vif_patch["before_sha256"]
                or hashlib.sha256(staged_vif.read_bytes()).hexdigest() != mfifo_patch["after_sha256"]):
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
        if "[vif-state] checks=427 failures=0;" not in control_log.read_text():
            raise RuntimeError("VIF state/role controls did not complete")
        vif_controls = {"checks": 427, "failures": 0, "private_staged_source_verified": True,
                        "source_sha256": mfifo_patch["after_sha256"], "log_sha256": hashlib.sha256(control_log.read_bytes()).hexdigest(),
                        "scope": "Packed modes, pending UNPACK/IRQ/STOP/ER1, split-tag and VU pointer state roundtrips, MRK, ERR.MII/ME1 and deterministic roles; no real threads or additional console execution."}
    cpcond_controls = None
    if args.suite == "cpcond":
        native = Path(receipt["runner"]).parent
        stage = native.parents[1]
        libraries = shlex.split(next(line.split("=", 1)[1] for line in (native / "build.ninja").read_text().splitlines()
                                    if line.startswith("  LINK_LIBRARIES =") and "libps2game.a" in line))
        libraries.remove("libps2game.a")
        libraries = [str(native / name) if name.endswith(".a") and not Path(name).is_absolute() else name
                     for name in libraries]
        helper = work / "cpcond-state-controls"
        bounded(["clang++", "-std=c++20", "-O2", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                 "-I", str(stage / "runtime/include"), "-I", str(stage / "runtime/src"),
                 str(ROOT / "tests/cpcond_state.cpp"), str(stage / "runtime/src/cop.cpp"), "-o", str(helper),
                 *libraries], work, env, "cpcond-state-build", 60)
        bounded([str(helper)], work, dict(env, ASAN_OPTIONS="detect_leaks=0"), "cpcond-state-run", 10)
        control_log = work / "cpcond-state-run.stderr"
        if "[cpcond-state] checks=196914 failures=0;" not in control_log.read_text():
            raise RuntimeError("CPCOND0 MMIO/state controls did not complete")
        cpcond_controls = {"checks": 196914, "failures": 0,
                           "log_sha256": hashlib.sha256(control_log.read_bytes()).hexdigest(),
                           "scope": "Own all-selection masks, 24 completion patterns, priority/IRQ masks and byte-exact MMIO-state roundtrips in versions 7/12/13. Only helper/harness are instrumented; no physical timing or further console observation."}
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
    acc_controls = accumulator_controls(receipt, work, env) if args.suite == "fpu-accumulator" and actual == expected else None
    native_logs = work / "native-logs"
    # Keep the launcher logs and their origin receipts for every control.
    shutil.copytree(logs[0].parent, native_logs, symlinks=True)
    result = {"accumulator_controls": acc_controls, "suite": args.suite, "fixture_sha256": frozen["elf_sha256"], "iso_sha256": iso_sha,
              "cache_story": cache_story, "vif_controls": vif_controls, "vu_controls": vu_controls,
              "cpcond_controls": cpcond_controls, "kernel_thread_controls": kernel_controls,
              "runner_sha256": receipt["executable_sha256"],
              "cases": len(layout["cases"]), "mailbox_bytes": len(actual),
              "mailbox_equal": actual == expected, "mismatches": mismatches,
              "native_mailbox": actual.hex(), "mailbox_sha256": hashlib.sha256(actual).hexdigest(),
              "native_log": str((native_logs / logs[0].name).relative_to(ROOT)),
              "stop": next(line for line in text.splitlines() if "[ee] stopped after" in line),
              "runtime_rev": receipt["runtime_rev"], "sdk_rev": receipt["sdk_rev"],
              "source_iso_unchanged": hashlib.sha256(iso.read_bytes()).hexdigest() == iso_sha}
    if args.suite in {"ipu-fifo", "ipu-command-data"} and actual == expected:
        result["ipu_fifo_controls"] = ipu_fifo_controls(receipt, work, env)
    (work / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    if actual != expected or not result["source_iso_unchanged"]:
        raise RuntimeError(f"EE reference mismatch; details: {work / 'result.json'}")
    if not args.keep_project:
        shutil.rmtree(project)
    print(f"[ee-reference:{args.suite}] {result['cases']} cases passed; all {len(actual)} mailbox bytes equal")
    print(json.dumps({"work": str(work.relative_to(ROOT)), "result": "passed"}))


if __name__ == "__main__":
    def interrupted(signum, frame):
        raise KeyboardInterrupt
    signal.signal(signal.SIGINT, interrupted)
    signal.signal(signal.SIGTERM, interrupted)
    main()
