#!/usr/bin/env python3
"""Whole-output contract for original EE/VU generators on owned inputs."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from ee_fixture import fixture


def digest(data):
    return hashlib.sha256(data).hexdigest()


def contract():
    value = json.loads((ROOT / "tests/fixtures/recompiler-contract.json").read_text())
    own = value["fixture"]
    if digest((ROOT / own["EE_source"]).read_bytes()) != own["EE_source_SHA256"]:
        raise ValueError("Owned EE fixture source differs from its recorded reference")
    return value


def inputs(value):
    own = value["fixture"]
    elf, _ = fixture()
    micro = struct.pack("<6I", *own["VU_words"]) + bytes(16384 - 24)
    if (digest(elf) != own["EE_ELF_SHA256"] or len(elf) != own["EE_ELF_bytes"] or
            digest(micro) != own["VU_recording_SHA256"]):
        raise ValueError("Owned generator input differs from its frozen identity")
    return {"program.elf": elf, "invalid.elf": bytes(64),
            "vu-input/" + own["VU_filename"]: micro,
            "bad-vu-input/0000000000000000_0000.bin": micro}


def prepare(work, value):
    work.mkdir()
    for name, data in inputs(value).items():
        path = work / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)


def verify(work, value):
    for name, data in inputs(value).items():
        if (work / name).read_bytes() != data:
            raise ValueError("Owned input changed during generation: " + name)
    host = "windows" if sys.platform == "win32" else "unix"
    output = {}
    for kind, expected in value["expected_generated_files"].items():
        directory = work / kind
        if sorted(p.name for p in directory.iterdir()) != sorted(expected):
            raise ValueError("Incomplete or additional generated files: " + kind)
        output[kind] = {}
        for name, original in expected.items():
            data = (directory / name).read_bytes()
            observed = digest(data)
            expected_bytes = original[host + "_bytes"]
            expected_sha = original[host + "_SHA256"]
            if len(data) != expected_bytes or observed != expected_sha:
                raise ValueError(f"Whole generated output differs: {kind}/{name}. "
                                 f"Expected {expected_bytes} bytes, SHA-256 {expected_sha}. "
                                 f"Found {len(data)} bytes, SHA-256 {observed}.")
            output[kind][name] = observed
    negative = work / "bad-vu"
    if sorted(p.name for p in negative.iterdir()) != ["vu1_table.cpp"]:
        raise ValueError("Mismatched VU key emitted a program")
    table = (negative / "vu1_table.cpp").read_text()
    if "register_programs(gen::kVuPrograms, 0u)" not in table:
        raise ValueError("Mismatched VU key was not rejected")
    return {"passed": True, "host": host, "generator_revision": value["generator_revision"],
            "EE_files": len(output["ee"]),
            "VU_files": len(output["vu"]), "VU_emitted_entries": value["fixture"]["VU_emitted_entries"],
            "whole_generated_files": output, "owned_inputs_unchanged": True,
            "wrong_VU_key_rejected": True, "actual_output_normalized": False,
            "guest_CPU_or_game_started": False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["prepare", "verify"])
    parser.add_argument("work", type=Path)
    parser.add_argument("--generator-revision", help="Revision reported by the tools under test")
    args = parser.parse_args()
    value = contract()
    if args.generator_revision is not None and args.generator_revision != value["generator_revision"]:
        parser.error(f'Whole-output reference expects generators {value["generator_revision"]}, '
                     f"but the tools report {args.generator_revision}.")
    if args.mode == "prepare":
        prepare(args.work, value)
    else:
        print("NATIVE_RECOMPILER_CHECK " + json.dumps(verify(args.work, value), sort_keys=True))


if __name__ == "__main__":
    main()
