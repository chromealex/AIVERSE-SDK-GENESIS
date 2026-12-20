#!/usr/bin/env bash
# Run with the pinned emsdk active. BUILD_ROOT is the external parent folder,
# shared with neither a native CMake tree nor the static site itself.
set -eu
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}"
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the pinned AIVERSE checkout}"
: "${EMSDK:?Activate the AIVERSE emsdk before building}"
src=$(cd "$(dirname "$0")" && pwd)
build="$BUILD_ROOT/lunar-web"
assets="$BUILD_ROOT/lunar-web-assets"
site="$BUILD_ROOT/lunar-web-site"
export PYTHONDONTWRITEBYTECODE=1
python3 "$src/web_assets.py" --out "$assets"
python3 "$src/web_atlas.py" --out "$assets"
python3 "$src/web_orbit.py" --out "$assets"
emcmake cmake -S "$src" -B "$build" -DCMAKE_BUILD_TYPE=Release \
  "-DAIVERSE_ROOT=$AIVERSE_ROOT" "-DLUNAR_WEB_ASSETS=$assets" \
  "-DCMAKE_CXX_FLAGS=-ffile-prefix-map=$EMSDK=emsdk" \
  "-DCMAKE_C_FLAGS=-ffile-prefix-map=$EMSDK=emsdk"
cmake --build "$build" --target genesis_lunar_web --parallel "${JOBS:-8}"
python3 "$src/web_stage.py" "$build" "$site"
