#!/bin/sh
set -eu
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT}" "${BUILD_ROOT:?Set BUILD_ROOT}"
test "$(git -C "$AIVERSE_ROOT" rev-parse HEAD)" = c5e0fffd57dd87bfadba64f05ce50342fc02ab11
git -C "$AIVERSE_ROOT" diff --quiet HEAD -- libraries/include/aiverselib/mechanics/Ecology.h
dir=research/cohort-reconciliation/discrete
mkdir -p "$BUILD_ROOT"
for mode in 0 1; do
    out="$BUILD_ROOT/cohort-discrete-$mode"
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -DAIVERSE_NUMERIC_FLOAT="$mode" \
        -isystem "$AIVERSE_ROOT" -isystem "$AIVERSE_ROOT/libraries/include" \
        "$dir/owner.cpp" -o "$out"
    python3 -B "$dir/check.py" --owner "$out" "$@"
done
