#!/usr/bin/env bash
# Local dependencies only. Reviewed source scripts are never curl-piped.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
BUILD_CLI=1
if [ "${1:-}" = --dependencies-only ] && [ $# -eq 1 ]; then
  BUILD_CLI=0
elif [ $# -ne 0 ]; then
  echo 'usage: scripts/bootstrap.sh [--dependencies-only]' >&2
  exit 2
fi
if [ "$BUILD_CLI" = 0 ] && [ ! -x "$ROOT/bin/ps2-reloaded" ]; then
  echo '--dependencies-only requires the prebuilt CLI from the extracted package.' >&2
  exit 1
fi
if [ "$(uname -s)" != Darwin ] || [ "$(uname -m)" != arm64 ]; then
  echo 'This bootstrap currently pins native graphics artifacts for macOS ARM64.' >&2
  exit 1
fi
python3 scripts/stage_sdl.py --check-root
mkdir -p .cache .tools .work docs/evidence
if [ ! -x .tools/python/bin/cmake ] || [ ! -x .tools/python/bin/ninja ]; then
  if command -v uv >/dev/null 2>&1; then
    UV_CACHE_DIR="$ROOT/.cache/uv" uv venv --allow-existing .tools/python
    UV_CACHE_DIR="$ROOT/.cache/uv" uv pip install --python .tools/python/bin/python 'cmake==4.1.3' 'ninja==1.13.0'
  else
    python3 -m venv .tools/python
    PIP_CACHE_DIR="$ROOT/.cache/pip" .tools/python/bin/python -m pip install 'cmake==4.1.3' 'ninja==1.13.0'
  fi
fi
export PATH="$ROOT/.tools/python/bin:$PATH"
python3 scripts/sign_local_tools.py
python3 scripts/fetch_upstreams.py
python3 scripts/stage_sdl.py
cmake -S .work/sdl2-source -B .work/sdl2-native -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$ROOT/.tools/native" \
  -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DSDL_TESTS=OFF \
  -DSDL_SOURCE_VERSION=2.32.10-g5d2495703-reloaded
cmake --build .work/sdl2-native -j 4
cmake --install .work/sdl2-native
cmake -S third_party/ps2-web-recomp -B .work/native-tools -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++
cmake --build .work/native-tools --target eerecomp vurecomp ps2runtime -j 4
python3 scripts/sign_local_tools.py --runtime-tools
if [ "$BUILD_CLI" = 1 ]; then
  "$ROOT/scripts/cargo.sh" build --release --workspace --locked
  "$ROOT/target/release/ps2-reloaded" --project "$ROOT" prepare-runtime-sources
  echo 'Local native dependencies and Rust CLI are ready.'
else
  "$ROOT/bin/ps2-reloaded" --project "$ROOT" prepare-runtime-sources
  echo 'Local native dependencies are ready; the packaged CLI was preserved.'
fi

