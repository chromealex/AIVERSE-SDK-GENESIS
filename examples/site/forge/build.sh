#!/usr/bin/env bash
# Builds what the tab «Собрать свою систему» computes with into OUT: model-core (the climate of a planet, src/ExoplanetReply.h)
# and surface-core (its ground, examples/Globe.cpp), each a .js and a .wasm. Run with the pinned emsdk active.
#   AIVERSE_ROOT=... examples/site/forge/build.sh OUT
set -eu
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the pinned AIVERSE checkout}"
here=$(cd "$(dirname "$0")" && pwd); src=$here/../../../src; out=${1:?Where to put the model}; mkdir -p "$out"; work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
# -ffp-contract=off as in CMakeLists.txt: the page and the command line give the same numbers.
flags=(-std=c++20 -O2 -ffp-contract=off -fwasm-exceptions -DAIVERSE_NUMERIC_FLOAT=0 -I"$src" -isystem "$AIVERSE_ROOT" -isystem "$AIVERSE_ROOT/libraries/include")
page=(-sMODULARIZE -sENVIRONMENT=worker,web,node -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=4MB -sEXPORTED_FUNCTIONS=_malloc,_free)
engine=("$AIVERSE_ROOT/engine/platform/PluginJson.cpp" "$AIVERSE_ROOT/engine/core/Fixed.cpp")
em++ "${flags[@]}" "$here/Model.cpp" "${engine[@]}" -o "$out/model-core.js" "${page[@]}" -sEXPORT_NAME=GenesisModel -sEXPORTED_RUNTIME_METHODS=ccall & first=$!
parts=("$here/Surface.cpp" "$src"/*.cpp "${engine[@]}" "$AIVERSE_ROOT/engine/platform/Plugins.cpp")
printf '%s\n' "${parts[@]}" | xargs -P "${JOBS:-4}" -I{} sh -c 'f=$1; w=$2; shift 2; em++ "$@" -c "$f" -o "$w/$(basename "$f" .cpp).o"' _ {} "$work" "${flags[@]}"
em++ -O2 -fwasm-exceptions "$work"/*.o -o "$out/surface-core.js" "${page[@]}" -sEXPORT_NAME=GenesisSurface -sFORCE_FILESYSTEM -sEXPORTED_RUNTIME_METHODS=ccall,FS
wait $first
