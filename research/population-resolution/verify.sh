#!/bin/sh
set -eu
export PYTHONDONTWRITEBYTECODE=1
d=research/population-resolution
python3 "$d/examples.py"
python3 "$d/rounding/check.py"
python3 "$d/timing/test_replay.py"
python3 "$d/timing/replay.py"
if [ "${1:-}" = --tables ]; then exit 0; fi
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}" "${AIVERSE_ROOT:?Set AIVERSE_ROOT}"
ctest --test-dir "$BUILD_ROOT/native" --output-on-failure
python3 "$d/replay.py" "$BUILD_ROOT/native"
sh "$d/scaling/verify.sh"
python3 tests/check_earth_ocean.py "$BUILD_ROOT/native"
