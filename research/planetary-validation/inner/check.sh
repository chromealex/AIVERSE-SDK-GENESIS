#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?Set BUILD_ROOT for external products}"
mkdir -p "$BUILD_ROOT"
for mode in 0 1; do
    c++ -std=c++20 -O2 -Wall -Wextra -Werror -DAIVERSE_NUMERIC_FLOAT="$mode" -I../../../src \
        probe.cpp ../../../src/Solvents.cpp -o "$BUILD_ROOT/inner-phase-$mode"
done
python3 -B compare.py "$BUILD_ROOT/inner-phase-0" "$BUILD_ROOT/inner-phase-1" "$@"
python3 -B boundaries.py "$BUILD_ROOT/inner-phase-0" "$BUILD_ROOT/inner-phase-1" "$@"
