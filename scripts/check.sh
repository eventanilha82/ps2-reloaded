#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
if [ $# -gt 1 ] || { [ $# -eq 1 ] && [ "$1" != --native ]; }; then
  echo 'usage: scripts/check.sh [--native]' >&2
  exit 2
fi
python3 scripts/repo_check.py
scripts/cargo.sh fmt --all --check
scripts/cargo.sh test --workspace --exclude runtime-bridge --locked
# Process-spawning cases must not inherit another case's advisory file lock.
# Keep all explicit contention/timeout scenarios; isolate only this test binary.
scripts/cargo.sh test -p runtime-bridge --locked -- --test-threads=1
scripts/cargo.sh clippy --workspace --all-targets --locked -- -D warnings
scripts/cargo.sh build --locked -p ps2-reloaded
python3 -m unittest discover -s tests -p 'test_*.py' -v
if [ "${1:-}" = --native ]; then
  scripts/cargo.sh build --locked -p ps2-reloaded --example build_gs_runner
  python3 third_party/ps2-web-recomp/scripts/test_vu_codegen.py clang++
  python3 scripts/native_smoke.py
  for test in analysis_tailcall elf_bss codegen_fallthrough; do
    python3 "third_party/ps2-web-recomp/tests/$test.py" --recompiler .work/native-tools/adapted/eerecomp
  done
  python3 scripts/ee_reference_smoke.py
  python3 scripts/ee_reference_smoke.py --suite cpcond
  python3 scripts/ee_reference_smoke.py --suite fpu-control
  python3 scripts/ee_reference_smoke.py --suite fpu-flags
  python3 scripts/ee_reference_smoke.py --suite fpu-status
  python3 scripts/ee_reference_smoke.py --suite fpu-div
  python3 scripts/ee_reference_smoke.py --suite fpu-sqrt
  python3 scripts/ee_reference_smoke.py --suite fpu-rsqrt-flags
  python3 scripts/ee_reference_smoke.py --suite fpu-rsqrt
  python3 scripts/ee_reference_smoke.py --suite fpu-divunit
  python3 scripts/ee_reference_smoke.py --suite fpu-minmax
  python3 scripts/ee_reference_smoke.py --suite fpu-mul
  python3 scripts/ee_reference_smoke.py --suite fpu-accumulator
  python3 scripts/ee_reference_smoke.py --suite vif
  python3 scripts/ee_reference_smoke.py --suite vif-partial
  python3 scripts/ee_reference_smoke.py --suite vif-stream
  python3 scripts/ee_reference_smoke.py --suite vif-stop
  python3 scripts/ee_reference_smoke.py --suite vif-error
  python3 scripts/ee_reference_smoke.py --suite vif-pointer
  python3 scripts/ee_reference_smoke.py --suite vif-irq
  python3 scripts/ee_reference_smoke.py --suite vif-tag
  python3 scripts/ee_reference_smoke.py --suite vif-tag-packed
  python3 scripts/ee_reference_smoke.py --suite vif-mfifo
  python3 scripts/ee_reference_smoke.py --suite vif-mfifo-irq
  python3 scripts/ee_reference_smoke.py --suite vif-mfifo-indirect
  python3 scripts/ee_reference_smoke.py --suite dma-chcr
  python3 scripts/ee_reference_smoke.py --suite ipu-dma
  python3 scripts/ee_reference_smoke.py --suite ipu-command-data
  python3 scripts/ee_reference_smoke.py --suite vu-clip
  python3 scripts/ee_reference_smoke.py --suite vu-fdiv
  python3 scripts/ee_reference_smoke.py --suite vu-efu
  python3 scripts/ee_reference_smoke.py --suite vu-flags
  python3 scripts/ee_reference_smoke.py --suite vu-p-timing
  python3 scripts/video_timing_smoke.py
  python3 scripts/video_phase_smoke.py
fi
