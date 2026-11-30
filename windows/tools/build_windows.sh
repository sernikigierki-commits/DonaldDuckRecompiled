#!/usr/bin/env bash
set -Eeuo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
python3 "$ROOT/tools/bootstrap_deps.py"
export LLVM_MINGW_ROOT="$ROOT/toolchains/llvm-mingw-20261117-ucrt-ubuntu-22.04-x86_64"
cmake -S "$ROOT" -B "$ROOT/out/windows" -G Ninja \
 -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/mingw-x64.cmake" -DCMAKE_BUILD_TYPE=Debug \
 -DDPC_BUILD_SDL_TEST=ON -DSDL2_DIR="$ROOT/deps/SDL2-2.32.10/x86_64-w64-mingw32/lib/cmake/SDL2"
cmake --build "$ROOT/out/windows" -j "${DPC_JOBS:-4}"
cp -n "$ROOT/deps/SDL2-2.32.10/x86_64-w64-mingw32/bin/SDL2.dll" "$ROOT/out/windows/"
cp -n "$LLVM_MINGW_ROOT/x86_64-w64-mingw32/bin/libwinpthread-1.dll" "$ROOT/out/windows/"
