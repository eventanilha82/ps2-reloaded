#!/usr/bin/env python3
"""Reproduce frozen CLIP input words using reviewed, pinned ps2autotests sources.

Requires an existing source tree. No download, target ELF or VU model is run;
the original ISC assembler/test bodies emit words into host arrays. Writes
only private .work/ output and never updates the published oracle.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import signal
import struct
import time

from ee_reference_smoke import ROOT, bounded


def prepare(source, host, metadata):
    for record in metadata["source_files"]:
        if hashlib.sha256((source / record["path"]).read_bytes()).hexdigest() != record["sha256"]:
            raise RuntimeError(f"Pinned source identity differs: {record['path']}")
    src = source / "tests/vu"
    (host / "upper").mkdir(parents=True)
    for name in ("test_runner.h", "upper/clip.cpp"):
        shutil.copyfile(src / name, host / name)
    (host / "assemble").symlink_to(src / "assemble", target_is_directory=True)
    (host / "tamtypes.h").write_text("""#pragma once
#include <cstddef>
#include <cstdint>
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;using u64=std::uint64_t;
using s8=std::int8_t;using s16=std::int16_t;using s32=std::int32_t;using s64=std::int64_t;
using vu128=volatile unsigned __int128;
""")
    (host / "common-ee.h").write_text('#pragma once\n#include "tamtypes.h"\n#include <cassert>\n#include <cstdio>\n#include <cstring>\n')
    bindings = (src / "assemble.h").read_text()
    prefix = """// Own host arrays replace target MMIO addresses.
alignas(16) extern unsigned long long host_micro0[512],host_micro1[2048];
alignas(16) extern unsigned char host_mem0[4096],host_mem1[16384];
"""
    bindings = bindings.replace("static VU::LIW *const vu0_micro", prefix + "static VU::LIW *const vu0_micro")
    for before, after in [("(VU::LIW *)0x11000000", "(VU::LIW *)host_micro0"),
                          ("(VU::LIW *)0x11008000", "(VU::LIW *)host_micro1"),
                          ("(u8 *)0x11004000", "host_mem0"), ("(u8 *)0x1100C000", "host_mem1")]:
        assert bindings.count(before) == 1
        bindings = bindings.replace(before, after)
    (host / "assemble.h").write_text(bindings)
    runner = (src / "test_runner.cpp").read_text()
    pieces = []
    for start, end in [("static const bool DEBUG_TEST_RUNNER", '// Helper to "sleep"'),
                       ("void TestRunner::RunnerExit()", "void TestRunner::InitRegisters()"),
                       ("void TestRunner::InitRegisters()", "void TestRunner::InitFlags()"),
                       ("u16 TestRunner::GetValueAddress", "void TestRunner::WrLoadFloatRegister"),
                       ("void TestRunner::WrLoadFloatRegister", "void TestRunner::WrSetIntegerRegister")]:
        at = runner.index(start)
        pieces.append(runner[at:runner.index(end, at)])
    capture = """// ISC runner ranges preserved verbatim; see licenses/ps2autotests-ISC.txt.
#include "test_runner.h"
#include <bit>
alignas(16) unsigned long long host_micro0[512]{},host_micro1[2048]{};
alignas(16) unsigned char host_mem0[4096]{},host_mem1[16384]{};
static unsigned host_case=0;
""" + "".join(pieces) + r'''
void TestRunner::Execute() {
    RunnerExit();
    InitRegisters();
    assert(vu_==0 && std::endian::native==std::endian::little);
    const unsigned count=addr_-start_;
    assert(count<256);
    std::printf("\n[vu-clip-program] {\"index\":%u,\"microcode_words\":[",host_case++);
    for(unsigned j=0;j<count;++j)
        std::printf("%s%u,%u",j?",":"",(u32)start_[j],(u32)(start_[j]>>32));
    std::printf("],\"data_words\":[");
    for(unsigned j=0;j<4096/4;++j) {
        u32 value;std::memcpy(&value,host_mem0+j*4,4);
        std::printf("%s%u",j?",":"",value);
    }
    std::printf("]}\n");
}
void TestRunner::PrintRegister(VU::Reg r,bool newline) {
    assert(r>=VU::VI00 && r<=VU::VI15 && host_case>0);
    std::printf("[vu-clip-observe] {\"index\":%u,\"vi\":%u}\n",host_case-1,unsigned(r-VU::VI00));
}
'''
    (host / "capture.cpp").write_text(capture)


def emitted_inputs(text, metadata):
    programs = []
    for line in text.splitlines():
        if line.startswith("[vu-clip-program] "):
            record = json.loads(line.split(" ", 1)[1])
            assert record["index"] == len(programs)
            record["observed_vi"] = []
            programs.append(record)
        elif line.startswith("[vu-clip-observe] "):
            record = json.loads(line.split(" ", 1)[1])
            programs[record["index"]]["observed_vi"].append(record["vi"])
    assert len(programs) == 16 and sum(len(p["observed_vi"]) for p in programs) == 28
    data = programs[0]["data_words"]
    assert len(data) == 1024 and all(p["data_words"] == data for p in programs)
    assert data[0x100 // 4:0x110 // 4] == [0xCCCCCCCC] * 4
    ranges, at = [], 0
    while at < len(data):
        end = at + 1
        while end < len(data) and data[end] == data[at]:
            end += 1
        if data[at]:
            ranges.append({"byte_offset": at * 4, "repeat": end - at, "word": f"{data[at]:08x}"})
        at = end
    result = {key: metadata[key] for key in ("schema", "notice", "source_revision", "source_files")}
    result.update(data_bytes=4096, data_sha256=hashlib.sha256(struct.pack("<1024I", *data)).hexdigest(),
                  data_ranges=ranges, programs=[])
    for program in programs:
        words = program["microcode_words"]
        assert len(words) % 2 == 0 and words[-4:] == [0x80000030, 0x400002FF, 0x80000030, 0x2FF]
        result["programs"].append({"index": program["index"], "observed_vi": program["observed_vi"],
            "microcode_pairs": [f"{words[i]:08x} {words[i+1]:08x}" for i in range(0, len(words), 2)]})
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True, help="Existing pinned ps2autotests source root")
    args = parser.parse_args()
    frozen = json.loads((ROOT / "tests/fixtures/vu-clip-programs.json").read_text())
    work = ROOT / ".work/vu-clip-emission" / str(time.time_ns())
    work.mkdir(parents=True)
    for name in ("home", "tmp"):
        (work / name).mkdir()
    prepare(args.source.resolve(), work / "host", frozen)
    host = work / "host"
    env = {"PATH": "/usr/bin:/bin:/usr/sbin:/sbin", "HOME": str(work / "home"), "TMPDIR": str(work / "tmp"),
           "LC_ALL": "C", "ASAN_OPTIONS": "detect_leaks=0"}
    bounded(["clang++", "-std=c++20", "-O2", "-fno-strict-aliasing", "-fsanitize=address,undefined",
             "-fno-sanitize-recover=all", "-I", str(host), str(host / "upper/clip.cpp"),
             str(host / "capture.cpp"), str(host / "assemble/block.cpp"), str(host / "assemble/ops.cpp"),
             "-o", str(work / "emitter")], work, env, "build", 60)
    actual = emitted_inputs(bounded([str(work / "emitter")], work, env, "emit", 10), frozen)
    (work / "programs.json").write_text(json.dumps(actual, indent=2) + "\n")
    # Recheck source identity after execution; never accept a changed producer.
    for record in frozen["source_files"]:
        if hashlib.sha256((args.source / record["path"]).read_bytes()).hexdigest() != record["sha256"]:
            raise RuntimeError("A producer source changed during emission")
    if actual != frozen:
        raise RuntimeError(f"CLIP input emission differs; review private output: {work}")
    print(json.dumps({"work": str(work.relative_to(ROOT)), "programs": 16, "inputs_equal": True}))


if __name__ == "__main__":
    def interrupted(signum, frame):
        raise KeyboardInterrupt
    signal.signal(signal.SIGINT, interrupted)
    signal.signal(signal.SIGTERM, interrupted)
    main()
