#!/usr/bin/env bash
# Reproduce the native Windows package using locked dependencies and original assets.
set -Eeuo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
if [[ $# != 3 ]]; then echo "Usage: $0 ORIGINAL_119W_ASSET_ROOT TESTED_NATIVE_ENGINE NEW_OUTPUT_DIRECTORY" >&2; exit 2; fi
ASSETS="$(realpath "$1")"; ENGINE="$(realpath "$2")"; OUTPUT="$(realpath -m "$3")"
[[ ! -e "$OUTPUT" ]] || { echo "Output already exists: $OUTPUT" >&2; exit 2; }
mkdir -p "$OUTPUT" "$ROOT/out/windows-builder"
exec > >(tee "$OUTPUT/build.log") 2>&1
cd "$ROOT"
python3 tools/bootstrap_builder.py
CC="$ROOT/toolchains/llvm-mingw-20261117-ucrt-ubuntu-22.04-x86_64/bin/x86_64-w64-mingw32-clang"
"$CC" -O2 -municode -mwindows -Wl,--no-insert-timestamp builder/windows120E/launcher.c -o out/windows-builder/Builder.exe
"$CC" -O2 -municode -mwindows -Wl,--no-insert-timestamp -DDPC_PLAY_LAUNCHER builder/windows120E/launcher.c -o out/windows-builder/PlayDonald.exe
python3 tools/stage_builder.py --source-assets "$ASSETS" --engine "$ENGINE" --dest "$OUTPUT/payload"
export WINEPREFIX="$ROOT/wine-prefix" WINEDEBUG=-all
python3 tools/run_bounded.py --output "$OUTPUT/nsis-build" --seconds 600 --cwd "$ROOT" -- wine deps/nsis/nsis-3.13/makensis.exe /V3 "/DPAYLOAD=Z:$OUTPUT/payload" "/DOUTPUT=Z:$OUTPUT/Setup.exe" "Z:$ROOT/builder/windows120E/Setup.nsi"
sha256sum "$OUTPUT/Setup.exe" > "$OUTPUT/Setup.exe.sha256"
