#!/bin/sh
set -eu
: "${BUILD_ROOT:?Set BUILD_ROOT on the designated external build volume}"
mkdir -p "$BUILD_ROOT"
for mode in 0 1; do
    c++ -std=c++20 -Wall -Wextra -Werror -O2 -DAIVERSE_NUMERIC_FLOAT="$mode" -I../../../src \
        star.cpp -o "$BUILD_ROOT/star-check-$mode"
    python3 -B verify.py "$BUILD_ROOT/star-check-$mode" "$@"
done
