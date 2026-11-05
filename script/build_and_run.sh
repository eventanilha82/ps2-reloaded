#!/usr/bin/env bash
# The CLI has no persistent GUI instance to stop. The game adapter takes an
# SDK lock and waits/reaps its runner. Never pkill unrelated game processes.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
"$ROOT/scripts/cargo.sh" build --locked -p ps2-reloaded
if [ "${1:-}" = --debug ]; then
  shift
  exec lldb -- "$ROOT/target/debug/ps2-reloaded" "$@"
fi
if [ $# -eq 0 ]; then
  exec "$ROOT/target/debug/ps2-reloaded" doctor
fi
exec "$ROOT/target/debug/ps2-reloaded" "$@"
