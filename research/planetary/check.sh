#!/bin/sh
# From the SDK root, after building both bridges against the pinned engine.
set -eu
: "${BUILD_ROOT:?Set BUILD_ROOT on the designated build volume}"
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the pinned checkout}"
export PYTHONDONTWRITEBYTECODE=1
base=research/planetary
ctest --test-dir "$BUILD_ROOT/native" --output-on-failure
for mode in 0 1; do
    python3 "$base/forcing/run.py" --bridge "$BUILD_ROOT/native/specimens$mode"
done
sh "$base/interior/check.sh"
python3 tests/check_planet_reference.py "$BUILD_ROOT/native"
c++ -std=c++20 -Wall -Wextra -Werror -pedantic -Isrc "$base/ocean/check.cpp" -o "$BUILD_ROOT/ocean-check"
python3 "$base/ocean/replay.py" "$BUILD_ROOT/ocean-check" "$BUILD_ROOT/native"
c++ -std=c++20 -Wall -Wextra -Werror -pedantic -O2 -Isrc "$base/ice-albedo/transport.cpp" -o "$BUILD_ROOT/transport"
"$BUILD_ROOT/transport" > "$BUILD_ROOT/transport.csv"
cmp "$BUILD_ROOT/transport.csv" "$base/ice-albedo/transport.csv"
python3 "$base/ice-albedo/run.py"
python3 "$base/ice-albedo/chart.py"
if [ "${1:-}" = --matrix ]; then
    for mode in 0 1; do
        python3 examples/earth_ocean.py "$BUILD_ROOT/native/specimens$mode"
    done
    python3 tests/check_earth_ocean.py "$BUILD_ROOT/native"
fi
