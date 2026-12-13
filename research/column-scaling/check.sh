#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?}" "${AIVERSE_ROOT:?}"
test "$(git -C "$AIVERSE_ROOT" rev-parse HEAD)" = c5e0fffd57dd87bfadba64f05ce50342fc02ab11
mkdir -p "$BUILD_ROOT"
for mode in 0 1; do
  c++ -std=c++20 -O2 -DAIVERSE_NUMERIC_FLOAT="$mode" -I../../src \
      -isystem "$AIVERSE_ROOT" -isystem "$AIVERSE_ROOT/libraries/include" \
      probe.cpp ../../src/Solvents.cpp -o "$BUILD_ROOT/scaling$mode"
  c++ -std=c++20 -O2 -DAIVERSE_NUMERIC_FLOAT="$mode" -I../../src \
      ../../tests/AtmosphereScale.cpp -o "$BUILD_ROOT/c1scale$mode"
done
python3 -B verify.py "$@"
python3 -B contract.py
python3 -B extended.py "$@"
python3 -B -m unittest -v test_results
