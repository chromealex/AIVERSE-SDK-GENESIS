#!/bin/sh
set -eu
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT}" "${BUILD_ROOT:?Set BUILD_ROOT}"
test "$(git -C "$AIVERSE_ROOT" rev-parse HEAD)" = c5e0fffd57dd87bfadba64f05ce50342fc02ab11
dir=research/population-resolution
for mode in 0 1; do
    out="$BUILD_ROOT/population-owner-$mode"
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -DAIVERSE_NUMERIC_FLOAT="$mode" \
        -isystem "$AIVERSE_ROOT" -isystem "$AIVERSE_ROOT/libraries/include" \
        "$dir/scaling/owner.cpp" -o "$out"
    "$out" --self-test
    if [ "${1:-}" != --self-test ]; then "$out" < "${1:-$dir/ledger.csv}"; fi
done
