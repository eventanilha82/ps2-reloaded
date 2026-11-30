#!/usr/bin/env python3
"""Exercise build -> build-gs -> verify/run with an own ELF and a real native GS."""
import argparse
import hashlib
import json
import platform
from pathlib import Path
import shutil
import stat
import struct
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from synthetic import make_iso
from boot_identity_fixture import fixture, read_ram
from ee_reference_smoke import bounded


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-archive", type=Path, required=True,
                        help="Local source archive matching native/gs_wgpu/source.json; no download")
    parser.add_argument("--cli", type=Path, default=ROOT / "target/debug/ps2-reloaded")
    parser.add_argument("--spu2", choices=("web-recomp", "pcsx2"), default="web-recomp")
    args = parser.parse_args()
    if sys.platform != "darwin" or platform.machine() != "arm64":
        parser.error("The native GS smoke currently requires macOS ARM64")
    archive = args.source_archive.resolve(strict=True)
    work = ROOT / ".work/gs-native-smoke" / str(time.time_ns())
    project = work / "Project d'Ação"
    for name in ("games", "third_party", ".work"):
        (project / name).mkdir(parents=True)
    # Sources are copied; only existing tool/runtime inputs are shared read-only.
    # The GS and all mutable CMake outputs belong to this isolated project.
    for name in ("native", "crates", "patches", "scripts", "licenses"):
        shutil.copytree(ROOT / name, project / name)
    (project / "tests").mkdir()
    for name in ("memory_card.cpp", "spu2_routing_inputs.hpp"):
        shutil.copy2(ROOT / "tests" / name, project / "tests" / name)
    for name in ("Cargo.toml", "Cargo.lock", "third_party/pins.toml"):
        shutil.copy2(ROOT / name, project / name)
    for source, target in [(ROOT / ".tools", project / ".tools"),
                           (ROOT / "third_party/ps2-web-recomp", project / "third_party/ps2-web-recomp"),
                           (ROOT / ".work/native-tools", project / ".work/native-tools")]:
        target.symlink_to(source, target_is_directory=True)
    manifest = (ROOT / "games/gow2.toml").read_text().replace('id = "gow2"', 'id = "gsprobe"').replace(
        'name = "God of War II"', 'name = "Own native GS integration fixture"')
    begin = manifest.index("boot_ids = ")
    end = manifest.index("\n", begin)
    (project / "games/gsprobe.toml").write_text(
        manifest[:begin] + 'boot_ids = ["SMOK_000.00"]' + manifest[end:])
    iso = make_iso(work / "Own fixture.ISO", elf=fixture())
    for name in ("home", "cache", "tmp"):
        (work / name).mkdir()
    env = {"PATH": "/usr/local/bin:/opt/homebrew/bin:/usr/bin:/bin:/usr/sbin:/sbin", "LC_ALL": "C",
           "HOME": str(work / "home"), "TMPDIR": str(work / "tmp"),
           "XDG_CACHE_HOME": str(work / "cache"), "REA_NO_FETCH": "1", "PS2_GS": "off",
           "SDL_AUDIODRIVER": "dummy"}
    cli = [str(args.cli.resolve()), "--project", str(project)]
    normal = json.loads(bounded([*cli, "build", str(iso), "--frames", "2", "--rounds", "2"],
                                work, env, "build", 300))
    state = project / ".work/ps2recomp"
    parent = state / "games/gsprobe/build.json"
    parent_hash = sha(parent)
    parent_runner_hash = sha(Path(normal["runner"]))
    normal_ram = work / "ordinary-boot.ram"
    bounded([*cli, "run", "gsprobe", "--headless", "--frames", "4", "--timeout", "30",
             "--scale", "1"], work, {**env, "PS2_DUMP": str(normal_ram)}, "ordinary-boot", 45)
    ordinary_boot = read_ram(normal_ram, "SMOK_000.00")
    selected = json.loads(bounded([*cli, "build-gs", "gsprobe", str(archive), "--spu2", args.spu2],
                                  work, env, "build-gs", 900))
    sidecar = parent.with_name("build-gs.json")
    sidecar_bytes = sidecar.read_bytes()
    artifact = Path(selected["build"]["runner"]).parent
    bounded([*cli, "verify", "gsprobe", "--native-gs"], work, env, "verify-native", 30)
    origin = json.loads((artifact / "origin.json").read_text())
    if selected.get("spu2") != args.spu2 or origin.get("spu2") != args.spu2:
        raise RuntimeError("Native SPU2 selection missing from receipt/origin")
    if origin.get("gs_session_format") != 5:
        raise RuntimeError("Native GS build must report the GS5 snapshot envelope")
    if origin["snapshot_format"] != (27 if args.spu2 == "pcsx2" else 26):
        raise RuntimeError("Native SPU2 snapshot contract differs")
    library_bundle = origin["library_bundle"]
    libraries = artifact / "libraries" / library_bundle["identity"]
    dylibs = [name for name in library_bundle["files"] if name.endswith(".dylib")]
    if len(dylibs) != 8:
        raise RuntimeError("Unexpected native runtime closure")
    policy = work / "deny-developer-runtime.sb"
    policy.write_text('(version 1)\n(allow default)\n(deny file-read* '
                      '(subpath "/opt/homebrew") (subpath '
                      + json.dumps(str(project / ".work/gs-wgpu"), ensure_ascii=False) + '))\n')
    probe = work / "developer-library-probe"
    source = work / "developer-library-probe.c"
    source.write_text('#include <dlfcn.h>\n#include <stdio.h>\n'
                      'int main(void) {void* p=dlopen("/opt/homebrew/opt/freetype/lib/libfreetype.6.dylib",'
                      'RTLD_LAZY|RTLD_LOCAL); if(!p){puts("DEVELOPER_LIBRARY_DENIED");return 73;} '
                      'dlclose(p);puts("DEVELOPER_LIBRARY_ALLOWED");return 0;}\n')
    bounded(["/usr/bin/clang", str(source), "-o", str(probe)], work, env, "probe-build", 30)
    bounded(["/usr/bin/codesign", "--force", "--sign", "-", "--timestamp=none", str(probe)],
            work, env, "probe-sign", 30)
    bounded([str(probe)], work, env, "probe-allowed", 15)
    denied = subprocess.run(["/usr/bin/sandbox-exec", "-f", str(policy), str(probe)],
                            env=env, capture_output=True, text=True, timeout=15)
    (work / "probe-denied.stdout").write_text(denied.stdout)
    (work / "probe-denied.stderr").write_text(denied.stderr)
    if denied.returncode != 73 or "DEVELOPER_LIBRARY_DENIED" not in denied.stdout:
        raise RuntimeError("The developer-library denial policy was not effective")
    runtime_cli = ["/usr/bin/sandbox-exec", "-f", str(policy), *cli]
    cache_resources = Path(origin["resource_directory"])
    parked = cache_resources.with_name(cache_resources.name + "-not-at-runtime")
    cache_resources.rename(parked)
    try:
        for scale in (1, 2, 4):
            native_ram = work / "native-boot.ram"
            run_env = {**env, "PS2_DUMP": str(native_ram)} if scale == 1 else env
            bounded([*runtime_cli, "run", "gsprobe", "--native-gs", "--headless", "--frames", "4",
                     "--timeout", "30", "--scale", str(scale)], work, run_env, f"run-{scale}x", 45)
            if scale == 1:
                native_boot = read_ram(native_ram, "SMOK_000.00")
                if native_boot != ordinary_boot:
                    raise RuntimeError("Native and ordinary guest boot identities differ")
    finally:
        parked.rename(cache_resources)
    # Runtime snapshots have an audio-specific header, checked before machine payload.
    snapshot = work / "own-native.state"
    direct = [str(artifact / "ps2run"), selected["build"]["elf"], "--disc", str(iso),
              "--memcard", str(work / "own-state-card.ps2"), "--frames", "4"]
    bounded([*direct, "--save-state", "2:" + str(snapshot)], work, env, "state-save", 30)
    data = snapshot.read_bytes()
    if data[:8] != b"PS2STATE" or struct.unpack_from("<I", data, 8)[0] != origin["snapshot_format"]:
        raise RuntimeError("Runtime snapshot header differs from its SPU2 receipt")
    inner = data.index(b"PS2MTL01")
    if struct.unpack_from("<I", data, inner + 8)[0] != origin["gs_session_format"]:
        raise RuntimeError("Actual GS envelope differs from its build origin")
    restored = bounded([*direct, "--load-state", str(snapshot)], work, env, "state-load", 30)
    if "[state] loaded frame 2" not in (work / "state-load.stderr").read_text():
        raise RuntimeError("Same-backend snapshot did not restore its saved frame")
    wrong = bytearray(data)
    struct.pack_into("<I", wrong, 8, 26 if args.spu2 == "pcsx2" else 27)
    wrong_path = work / "own-wrong-audio-version.state"
    wrong_path.write_bytes(wrong)
    rejected = subprocess.run([*direct, "--load-state", str(wrong_path)], cwd=work, env=env,
                              capture_output=True, text=True, timeout=30)
    (work / "state-wrong-version.stdout").write_text(rejected.stdout)
    (work / "state-wrong-version.stderr").write_text(rejected.stderr)
    if (rejected.returncode == 0 or "state from another graphics/SPU2 backend or version" not in rejected.stderr
            or "[state] loaded" in rejected.stderr or snapshot.read_bytes() != data):
        raise RuntimeError("Incompatible SPU2 snapshot was not rejected at the header")
    card = Path(normal["save_dir"]) / "card.ps2"
    card_hash = sha(card) if card.exists() else None
    refusals = []

    def refuse(label, arguments, reason):
        logs = set((state / "logs").glob("*.log"))
        result = subprocess.run([*cli, *arguments], cwd=ROOT, env=env,
                                capture_output=True, text=True, timeout=30)
        (work / (label + ".stdout")).write_text(result.stdout)
        (work / (label + ".stderr")).write_text(result.stderr)
        if result.returncode == 0 or reason not in result.stderr:
            raise RuntimeError(f"{label}: refusal missing ({reason}); {result.stderr[-2000:]}")
        if logs != set((state / "logs").glob("*.log")):
            raise RuntimeError(f"{label}: refused command launched a runner")
        refusals.append(label)

    command = ["run", "gsprobe", "--native-gs", "--headless", "--frames", "4", "--scale", "2"]
    for label, file, reason in [
            ("changed-shader", artifact / "resources/default.metallib", "Native GS resource changed"),
            ("changed-origin", artifact / "origin.json", "Native GS origin hash changed"),
            ("changed-runner", artifact / "ps2run", "Runner SHA-256 differs"),
            ("changed-elf", Path(selected["build"]["elf"]), "Boot ELF SHA-256 differs"),
            ("changed-transitive-library", libraries / "libsharpyuv.0.dylib", "macOS library bundle changed"),
            ("changed-library-notice", libraries / "notices/project/licenses/freetype-2.15.0-FTL.txt",
             "macOS library bundle changed")]:
        original = file.read_bytes()
        mode = stat.S_IMODE(file.stat().st_mode)
        try:
            # Only this test's private copy; installed Homebrew files are never edited.
            file.chmod(mode | stat.S_IWUSR)
            file.write_bytes(original + b"own negative control")
            refuse(label, command, reason)
        finally:
            file.write_bytes(original)
            file.chmod(mode)
    resource = artifact / "resources/default.metallib"
    saved = resource.with_name("saved.metallib")
    resource.rename(saved)
    try:
        resource.symlink_to(saved)
        refuse("linked-shader", command, "must not be a link")
    finally:
        resource.unlink()
        saved.rename(resource)
    disc = artifact / "disc"
    saved_disc = artifact / "saved-disc"
    disc.rename(saved_disc)
    try:
        disc.symlink_to(saved_disc, target_is_directory=True)
        refuse("linked-disc-directory", command, "disc directory is not private")
    finally:
        disc.unlink()
        saved_disc.rename(disc)
    extra_library = libraries / "unlisted.dylib"
    try:
        extra_library.write_text("own unexpected library control")
        refuse("unlisted-library", command, "missing/extra files")
    finally:
        extra_library.unlink()
    for label, change, reason in [
            ("wrong-backend", lambda value: value.update(backend="wgpu"), "Native GS origin differs"),
            ("wrong-spu2", lambda value: value.update(spu2="web-recomp" if args.spu2 == "pcsx2" else "pcsx2"), "Native GS origin differs"),
            ("wrong-game", lambda value: value["build"].update(game_id="gow1"), "belongs to another game"),
            ("escaped-elf", lambda value: value["build"].update(elf=str(work / "outside.elf")),
             "outside their registered artifact"),
            ("escaped-save", lambda value: value["build"].update(save_dir=str(work / "outside-card")),
             "save directory differs")]:
        value = json.loads(sidecar_bytes)
        change(value)
        try:
            sidecar.write_text(json.dumps(value))
            refuse(label, command, reason)
        finally:
            sidecar.write_bytes(sidecar_bytes)
    refuse("unbounded-headless", ["run", "gsprobe", "--native-gs", "--headless"], "need --frames")
    # A failed replacement cannot change the selected artifact. Alter only
    # this test's own AOT archive, then prove the linked native build still runs.
    aot = Path(normal["runner"]).parent / "libps2game.a"
    original_aot = aot.read_bytes()
    try:
        aot.write_bytes(original_aot + b"own stale-AOT control")
        refuse("stale-aot-rebuild", ["build-gs", "gsprobe", str(archive)], "AOT archive/runtime binding changed")
        if sidecar.read_bytes() != sidecar_bytes:
            raise RuntimeError("Failed rebuild replaced the selected native receipt")
        bounded([*cli, "run", "gsprobe", "--native-gs", "--headless", "--frames", "4",
                 "--timeout", "30", "--scale", "2"], work, env, "retained-after-failure", 45)
    finally:
        aot.write_bytes(original_aot)
    bounded([*cli, "verify", "gsprobe"], work, env, "verify-ordinary", 30)
    bounded([*cli, "run", "gsprobe", "--headless", "--frames", "4", "--timeout", "30",
             "--scale", "1"], work, env, "run-ordinary", 45)
    if (sha(parent) != parent_hash or sha(Path(normal["runner"])) != parent_runner_hash
            or sidecar.read_bytes() != sidecar_bytes
            or (sha(card) if card.exists() else None) != card_hash):
        raise RuntimeError("Native integration changed the ordinary build or saved card")
    report = {"format": 1, "complete": True, "project": str(project), "backend": selected["backend"],
              "spu2": args.spu2, "snapshot_format": origin["snapshot_format"],
              "guest_boot_identity": native_boot, "ordinary_boot_identity_equal": True,
              "same_backend_snapshot_restore": True, "wrong_audio_header_refused": True,
              "snapshot_sha256": sha(snapshot), "wrong_audio_header_exit": rejected.returncode,
              "cli_sha256": sha(args.cli), "native_runner_sha256": sha(artifact / "ps2run"),
              "origin_sha256": selected["origin_sha256"], "source_archive_sha256": sha(archive),
              "scales": [1, 2, 4], "finite_frames_per_run": 4, "negative_controls": refusals,
              "compiled_resource_cache_absent_during_runs": True,
              "developer_library_denial_control_exit": denied.returncode,
              "developer_libraries_and_GS_build_cache_denied_during_runs": True,
              "bundled_dylibs": dylibs,
              "ordinary_runtime_still_runs": True,
              "ordinary_receipt_and_runner_unchanged": True, "card_unchanged": True,
              "failed_rebuild_retained_runnable_artifact": True,
              "scope": "Actual CLI and source-built native GS; own input only, dummy audio, no window, "
                       "game fidelity, sustained FPS, notarization or other-platform acceptance"}
    (work / "result.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({"result": str(work / "result.json"), **report}, indent=2))


if __name__ == "__main__":
    main()
