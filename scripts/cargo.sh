#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
export CARGO_HOME="$ROOT/.cache/cargo"
export CARGO_TARGET_DIR="$ROOT/target"
exec cargo "$@"

