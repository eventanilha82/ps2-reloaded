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
if [ "$(uname -s)" = Linux ]; then
  GS_INPUTS="$ROOT/share/gs-source"
  if [ -e "$ROOT/package.json" ] || [ -e "$GS_INPUTS" ] || [ -L "$GS_INPUTS" ]; then
    python3 scripts/package_framework.py --verify-installed "$ROOT"
  fi
  # Use the installed Debian development profile; never install system tools.
  # Only the translator executables use clang19/libc++. GS/runtime use the
  # existing clang/libstdc++ profile; do not export a different CXXFLAGS.
  for tool in clang++ clang++-19 cmake ninja pkg-config; do
    command -v "$tool" >/dev/null || { echo "Required installed Linux tool: $tool" >&2; exit 1; }
  done
  python3 scripts/stage_sdl.py --check-root
  python3 scripts/fetch_upstreams.py --sources-only
  python3 scripts/stage_sdl.py
  cmake -S .work/sdl2-source -B .work/sdl2-native -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$ROOT/.tools/native" \
    -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DSDL_TESTS=OFF \
    -DSDL_X11=ON -DSDL_WAYLAND=ON -DSDL_ALSA=ON -DSDL_PULSEAUDIO=ON -DSDL_VULKAN=ON \
    -DSDL_SOURCE_VERSION=2.32.10-g5d2495703-reloaded
  cmake --build .work/sdl2-native --parallel 4
  cmake --install .work/sdl2-native
  python3 - <<'PYSDL'
from pathlib import Path
text = Path('.tools/native/include/SDL2/SDL_config.h').read_text()
for feature in ('SDL_VIDEO_DRIVER_X11', 'SDL_VIDEO_DRIVER_WAYLAND',
                'SDL_VIDEO_VULKAN', 'SDL_AUDIO_DRIVER_ALSA', 'SDL_AUDIO_DRIVER_PULSEAUDIO'):
    if '#define ' + feature + ' 1' not in text:
        raise SystemExit('Missing Linux SDL development dependency for ' + feature)
PYSDL
  mkdir -p .work/native-tools
  if [ "$BUILD_CLI" = 1 ]; then
    scripts/cargo.sh build --release --workspace --locked
    CLI="$ROOT/target/release/ps2-reloaded"
  else
    CLI="$ROOT/bin/ps2-reloaded"
  fi
  "$CLI" --project "$ROOT" prepare-runtime-sources
  SHADERC_ARCHIVE="$GS_INPUTS/dependencies/shaderc-source.tar.gz"
  if [ -f "$SHADERC_ARCHIVE" ]; then
    python3 scripts/prepare_gs_vulkan.py --archive "$SHADERC_ARCHIVE"
  else
    python3 scripts/prepare_gs_vulkan.py --download
  fi
  echo 'Linux native-GS dependencies ready; build-gs --iso performs the EE/VU build.'
  exit 0
fi
if [ "$(uname -s)" != Darwin ] || [ "$(uname -m)" != arm64 ]; then
  echo 'This bootstrap currently pins native graphics artifacts for macOS ARM64.' >&2
  exit 1
fi
GPU_PROFILE=web-recomp
if [ -e package.json ] || [ -L package.json ]; then
  GPU_PROFILE="$(python3 -B - <<'PYPROFILE'
from pathlib import Path
import sys
sys.path.insert(0, str(Path.cwd() / 'scripts'))
from package_macos import verify
gs = verify(Path.cwd(), installed=True).get('native_gs', {})
print('native-gs' if gs.get('default_backend_changed') else 'web-recomp')
PYPROFILE
)"
fi
python3 scripts/stage_sdl.py --check-root
mkdir -p .cache .tools .work docs/evidence
python3 scripts/stage_macos_tools.py
if [ ! -x .tools/python/bin/cmake ] || [ ! -x .tools/python/bin/ninja ]; then
  TOOL_VERSIONS="$(python3 scripts/stage_macos_tools.py --versions)"
  read -r CMAKE_VERSION NINJA_VERSION <<< "$TOOL_VERSIONS"
  if command -v uv >/dev/null 2>&1; then
    UV_CACHE_DIR="$ROOT/.cache/uv" uv venv --allow-existing .tools/python
    UV_CACHE_DIR="$ROOT/.cache/uv" uv pip install --python .tools/python/bin/python "cmake==$CMAKE_VERSION" "ninja==$NINJA_VERSION"
  else
    python3 -m venv .tools/python
    PIP_CACHE_DIR="$ROOT/.cache/pip" .tools/python/bin/python -m pip install "cmake==$CMAKE_VERSION" "ninja==$NINJA_VERSION"
  fi
fi
export PATH="$ROOT/.tools/python/bin:$PATH"
python3 scripts/sign_local_tools.py
if [ "$GPU_PROFILE" = native-gs ]; then
  python3 scripts/fetch_upstreams.py --sources-only
else
  python3 scripts/fetch_upstreams.py
fi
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

