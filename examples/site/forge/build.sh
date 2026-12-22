#!/usr/bin/env bash
# Builds the model of the tab «Собрать свою систему» into OUT (model-core.js, model-core.wasm). Run with the pinned emsdk active.
#   AIVERSE_ROOT=... examples/site/forge/build.sh OUT
set -eu
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the pinned AIVERSE checkout}"
here=$(cd "$(dirname "$0")" && pwd); src=$here/../../../src; out=${1:?Where to put the model}; mkdir -p "$out"
# -ffp-contract=off as in CMakeLists.txt: the page and the command line give the same numbers.
em++ -std=c++20 -O2 -ffp-contract=off -fexceptions -DAIVERSE_NUMERIC_FLOAT=0 -I"$src" -isystem "$AIVERSE_ROOT" -isystem "$AIVERSE_ROOT/libraries/include" \
  "$here/Model.cpp" "$AIVERSE_ROOT/engine/platform/PluginJson.cpp" "$AIVERSE_ROOT/engine/core/Fixed.cpp" -o "$out/model-core.js" \
  -sMODULARIZE -sEXPORT_NAME=GenesisModel -sENVIRONMENT=worker,web,node -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=4MB \
  -sEXPORTED_FUNCTIONS=_malloc,_free -sEXPORTED_RUNTIME_METHODS=ccall
