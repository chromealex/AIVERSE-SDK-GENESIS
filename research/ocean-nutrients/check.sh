#!/bin/sh
# From the repository root with an external, already configured build directory.
set -eu
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}"
case "$BUILD_ROOT" in /*) ;; *) echo 'Use an absolute BUILD_ROOT' >&2; exit 1 ;; esac
export PYTHONDONTWRITEBYTECODE=1
for mode in 0 1; do
  c++ -Wall -Wextra -Werror -std=c++20 -O2 -DAIVERSE_NUMERIC_FLOAT=$mode -Isrc tests/OceanSamples.cpp -o "$BUILD_ROOT/samples$mode"
done
cd research/ocean-nutrients
python3 -B -m unittest discover
python3 -B observations/test_section.py
for mode in 0 1; do
  python3 -B observations/section.py "$BUILD_ROOT/samples$mode"
done
python3 -B run.py "$BUILD_ROOT" "$@"
python3 -B audit.py
