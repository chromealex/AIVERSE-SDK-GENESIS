#!/usr/bin/env bash
# Builds the stage of single models into OUT. Run with the pinned emsdk active (AGENTS.md).
#   AIVERSE_ROOT=... BUILD_ROOT=... examples/stage/build.sh OUT
set -eu
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the pinned AIVERSE checkout}"
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}"
src=$(cd "$(dirname "$0")" && pwd); out=${1:?Where to put the files}; mkdir -p "$out"
emcmake cmake -S "$src" -B "$BUILD_ROOT/stage" -DCMAKE_BUILD_TYPE=Release "-DAIVERSE_ROOT=$AIVERSE_ROOT" > /dev/null
cmake --build "$BUILD_ROOT/stage" --target genesis_stage --parallel "${JOBS:-8}"
cp "$BUILD_ROOT/stage/stage-engine.js" "$BUILD_ROOT/stage/stage-engine.wasm" "$BUILD_ROOT/stage/THIRD_PARTY_NOTICES.txt" "$src/stage.js" "$out/"
