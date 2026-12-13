#!/bin/sh
set -eu
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}"
native=${1:-"$BUILD_ROOT/native"}
out=$(mktemp -d "$BUILD_ROOT/season.XXXXXX")
for mode in 0 1; do
    "${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -pedantic -DAIVERSE_NUMERIC_FLOAT=$mode \
        -Isrc research/season/check.cpp -o "$out/check$mode"
    "$out/check$mode"
    "$out/check$mode" --csv > "$out/orbit$mode.csv"
done
cmp "$out/orbit0.csv" "$out/orbit1.csv"
python3 -B tests/check_planet_reference.py "$native" --candidate "$out/orbit0.csv"
