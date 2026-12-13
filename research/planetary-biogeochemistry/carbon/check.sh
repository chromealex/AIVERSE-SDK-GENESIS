#!/bin/sh
set -eu
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}"
cd "$(dirname "$0")"
for mode in 0 1; do
    out="$BUILD_ROOT/c4-carbon-$mode"
    c++ -std=c++20 -O2 -Wall -Wextra -Werror -DAIVERSE_NUMERIC_FLOAT=$mode -I../../../src surface.cpp -o "$out"
    "$out" > "$out.csv"
done
cmp "$BUILD_ROOT/c4-carbon-0.csv" "$BUILD_ROOT/c4-carbon-1.csv"
if [ "${1:-}" = --write ]; then
    cp "$BUILD_ROOT/c4-carbon-0.csv" surface.csv
fi
cmp "$BUILD_ROOT/c4-carbon-0.csv" surface.csv
python3 -B test_carbon.py
python3 -B experiment.py "$@"
