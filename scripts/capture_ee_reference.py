#!/usr/bin/env python3
"""Capture the original EE fixture through an installed PCSX2's local PINE API.

This developer tool briefly opens reference windows. It only writes private
.work/ captures, never updates the frozen oracle and never opens player cards.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from ee_fixture import fixture as ee_fixture
from fpu_control_fixture import fixture as fpu_control_fixture
from fpu_flags_fixture import fixture as fpu_flags_fixture
from fpu_status_fixture import fixture as fpu_status_fixture
from fpu_div_fixture import fixture as fpu_div_fixture
from fpu_sqrt_fixture import fixture as fpu_sqrt_fixture
from fpu_minmax_fixture import fixture as fpu_minmax_fixture
from fpu_mul_fixture import fixture as fpu_mul_fixture
from fpu_accumulator_fixture import fixture as accumulator_fixture
from fpu_rsqrt_flags_fixture import fixture as fpu_rsqrt_flags_fixture
from fpu_rsqrt_fixture import fixture as fpu_rsqrt_fixture
from vif_fixture import fixture as vif_fixture
from vu_clip_fixture import fixture as vu_clip_fixture

GENERATORS = {"ee": ee_fixture, "fpu-control": fpu_control_fixture, "fpu-flags": fpu_flags_fixture, "fpu-status": fpu_status_fixture,
              "fpu-div": fpu_div_fixture, "fpu-sqrt": fpu_sqrt_fixture,
              "fpu-minmax": fpu_minmax_fixture, "fpu-mul": fpu_mul_fixture,
              "fpu-accumulator": accumulator_fixture,
              "fpu-rsqrt-flags": fpu_rsqrt_flags_fixture, "fpu-rsqrt": fpu_rsqrt_fixture,
              "vif": vif_fixture, "vu-clip": vu_clip_fixture}


def request(connection, commands):
    deadline = time.monotonic() + 2

    def receive(count):
        data = bytearray()
        while len(data) < count:
            if time.monotonic() >= deadline:
                raise TimeoutError("PINE reply deadline")
            part = connection.recv(count - len(data))
            if not part:
                raise RuntimeError("PINE EOF")
            data.extend(part)
        return bytes(data)
    connection.sendall(struct.pack("<I", len(commands) + 4) + commands)
    size = struct.unpack("<I", receive(4))[0]
    if not 5 <= size <= 450000:
        raise RuntimeError("Invalid PINE reply size")
    reply = receive(size - 4)
    if reply[0]:
        raise RuntimeError("PINE request refused")
    return reply[1:]


def capture(executable, bios, elf_path, layout, directory, mode):
    data = directory / "data/PCSX2"
    (data / "inis").mkdir(parents=True)
    (data / "bios").mkdir()
    shutil.copyfile(bios, data / "bios/bios.bin")
    settings = f"""[UI]
SettingsVersion = 1
SetupWizardIncomplete = false
RenderToSeparateWindow = true
PauseOnFocusLoss = false
[AutoUpdater]
CheckAtStartup = false
[EmuCore]
EnableDiscordPresence = false
EnablePINE = true
PINESlot = 28011
EnableCheats = false
EnableWideScreenPatches = false
EnableNoInterlacingPatches = false
EnableGameFixes = false
SaveStateOnShutdown = false
[Filenames]
BIOS = bios.bin
[MemoryCards]
Slot1_Enable = false
Slot2_Enable = false
[EmuCore/GS]
Renderer = 11
upscale_multiplier = 1
[EmuCore/CPU/Recompiler]
EnableEE = {'true' if mode == 'recompiler' else 'false'}
[SPU2/Mixing]
FinalVolume = 0
[SPU2/Output]
OutputModule = nullout
[InputSources]
Keyboard = false
Mouse = false
SDL = false
"""
    ini = data / "inis/PCSX2.ini"
    ini.write_text(settings)
    (directory / "settings-before.ini").write_text(settings)
    command = [str(executable), "-datapath", str(directory / "data"), "-nogui", "-earlyconsolelog",
               "-logfile", str(directory / "emulog.txt"), "-fastboot", str(elf_path)]
    commands = b"".join(struct.pack("<BI", 3, layout["mailbox"] + at) for at in range(0, layout["bytes"], 8))
    result = {"mode": mode, "fixture_sha256": hashlib.sha256(elf_path.read_bytes()).hexdigest(),
              "settings_sha256_before": hashlib.sha256(ini.read_bytes()).hexdigest(),
              "mailbox": None, "forced_kill": False}
    start = time.monotonic()
    with tempfile.TemporaryDirectory(prefix="ps2-ee-", dir="/tmp") as short_ipc:
        # A short, owner-only directory avoids AF_UNIX pathname truncation.
        os.chmod(short_ipc, 0o700)
        sockpath = Path(short_ipc) / "pcsx2.sock"
        env = {"PATH": "/usr/bin:/bin:/usr/sbin:/sbin", "LC_ALL": "en_US.UTF-8",
               "TMPDIR": short_ipc, "XDG_RUNTIME_DIR": short_ipc,
               "XDG_CACHE_HOME": str(directory / "cache"),
               "XDG_CONFIG_HOME": str(directory / "config"),
               "XDG_DATA_HOME": str(directory / "share"),
               "QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM": "1"}
        with (directory / "run.log").open("wb") as log:
            child = subprocess.Popen(command, cwd=directory, env=env, stdin=subprocess.DEVNULL,
                                     stdout=log, stderr=log, start_new_session=True, umask=0o077)
            try:
                (directory / "process.json").write_text(json.dumps(
                    {"pid": child.pid, "command": command, "isolated_profile": True,
                     "memory_cards_disabled": True, "loaded_snapshot": False}, indent=2) + "\n")
                while time.monotonic() - start < 45:
                    if child.poll() is not None:
                        raise RuntimeError("Reference exited before fixture completion")
                    try:
                        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as connection:
                            connection.settimeout(1)
                            connection.connect(str(sockpath))
                            payload = request(connection, commands)
                            if len(payload) == layout["bytes"] and struct.unpack_from("<I", payload)[0] == layout["done"]:
                                if request(connection, commands) != payload:
                                    raise RuntimeError("Unstable completed mailbox")
                                version = request(connection, b"\x08")
                                result["version"] = version[4:].rstrip(b"\0").decode()
                                result["vm_status"] = struct.unpack("<I", request(connection, b"\x0f"))[0]
                                result["mailbox"] = payload.hex()
                                result["mailbox_stable"] = True
                                break
                    except (FileNotFoundError, ConnectionRefusedError, TimeoutError):
                        pass
                    except RuntimeError as error:
                        if str(error) != "PINE request refused":
                            raise
                    time.sleep(0.1)
                if result["mailbox"] is None:
                    raise RuntimeError("No completed fixture mailbox within 45 seconds")
                result["stop"] = "fixture completed; supervisor requested shutdown"
            except BaseException as error:
                result["error"] = type(error).__name__ + ": " + str(error)
                raise
            finally:
                if child.poll() is None:
                    try:
                        os.killpg(child.pid, signal.SIGTERM)
                    except ProcessLookupError:
                        pass
                    try:
                        child.wait(timeout=3)
                    except subprocess.TimeoutExpired:
                        try:
                            os.killpg(child.pid, signal.SIGKILL)
                        except ProcessLookupError:
                            pass
                        child.wait()
                        result["forced_kill"] = True
                result.update(returncode=child.returncode, reaped=True, wall_seconds=time.monotonic() - start)
                (directory / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    if result["forced_kill"] or result["returncode"] != 0:
        raise RuntimeError("Reference did not shut down cleanly; see result.json")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pcsx2", type=Path, required=True)
    parser.add_argument("--bios", type=Path, required=True, help="Read-only existing BIOS file")
    parser.add_argument("--suite", choices=tuple(GENERATORS), default="ee")
    args = parser.parse_args()
    if sys.platform not in ("darwin", "linux"):
        parser.error("This capture tool uses the Unix PINE transport")
    executable, bios = args.pcsx2.resolve(strict=True), args.bios.resolve(strict=True)
    work = ROOT / ".work/ee-reference" / str(time.time_ns())
    work.mkdir(parents=True)
    elf, layout = GENERATORS[args.suite]()
    elf_path = work / "Fixture.elf"
    elf_path.write_bytes(elf)
    results = []
    for mode in ("recompiler", "interpreter"):
        directory = work / mode
        directory.mkdir()
        results.append(capture(executable, bios, elf_path, layout, directory, mode))
    record = {"suite": args.suite, "reference_executable_sha256": hashlib.sha256(executable.read_bytes()).hexdigest(),
              "bios_sha256": hashlib.sha256(bios.read_bytes()).hexdigest(),
              "fixture_sha256": hashlib.sha256(elf).hexdigest(), "modes": results,
              "modes_equal": results[0]["mailbox"] == results[1]["mailbox"]}
    (work / "capture.json").write_text(json.dumps(record, indent=2) + "\n")
    if not record["modes_equal"]:
        raise RuntimeError(f"Reference modes disagree; preserved captures: {work}")
    print(json.dumps({"work": str(work.relative_to(ROOT)), "modes_equal": True}))


if __name__ == "__main__":
    def interrupted(signum, frame):
        raise KeyboardInterrupt
    signal.signal(signal.SIGINT, interrupted)
    signal.signal(signal.SIGTERM, interrupted)
    main()
