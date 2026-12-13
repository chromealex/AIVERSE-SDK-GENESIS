#!/bin/sh
set -eu
: "${BUILD_ROOT:?}" "${AIVERSE_ROOT:?}"
cd "$(dirname "$0")"
for m in 0 1; do
    c++ -std=c++20 -O2 -shared -fPIC -DAIVERSE_NUMERIC_FLOAT="$m" -I../../src \
      -isystem "$AIVERSE_ROOT" -isystem "$AIVERSE_ROOT/libraries/include" \
      owners/native.cpp owners/bridge.cpp ../../src/Solvents.cpp -o "$BUILD_ROOT/hydro$m.so"
done
