#!/usr/bin/env bash
set -Eeuo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
python3 "$ROOT/tools/bootstrap_deps.py"
python3 "$ROOT/tools/bootstrap_media.py"
export LLVM_MINGW_ROOT="$ROOT/toolchains/llvm-mingw-20261117-ucrt-ubuntu-22.04-x86_64"
cmake -S "$ROOT" -B "$ROOT/out/windows-game" -G Ninja \
 -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/mingw-x64.cmake" -DCMAKE_BUILD_TYPE=Debug \
 -DDPC_BUILD_WINDOWS_ENGINE=ON \
 -DSDL2_DIR="$ROOT/deps/SDL2-2.32.10/x86_64-w64-mingw32/lib/cmake/SDL2"
cmake --build "$ROOT/out/windows-game" -j "${DPC_JOBS:-4}" --target DonaldRecompiled dpc_game_input_driver dpc_windows_integration_test dpc_memory_test dpc_strncpy_test dpc_strncat_test
# Select a NEW staging path explicitly. Existing checkpoint binaries are immutable.
if [[ $# -gt 0 ]]; then python3 "$ROOT/tools/stage_windows.py" "$ROOT/out/windows-game/DonaldRecompiled.exe" "$1"; fi
