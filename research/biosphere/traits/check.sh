#!/bin/sh
set -eu
: "${BUILD_ROOT:?Set BUILD_ROOT}" "${AIVERSE_ROOT:?Set AIVERSE_ROOT}"
here=research/biosphere/traits
out=$(mktemp -d "$BUILD_ROOT/traits.XXXXXX")
for mode in 0 1; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O2 -DAIVERSE_NUMERIC_FLOAT=$mode \
        -I. -isystem "$AIVERSE_ROOT" "$here/check.cpp" -o "$out/check$mode"
    "$out/check$mode" > "$out/labels$mode.csv"
    python3 -B "$here/plugin.py" "$BUILD_ROOT/native/specimens$mode" > "$out/ocean$mode.csv"
done
for table in labels ocean; do
    cmp "$out/${table}0.csv" "$out/${table}1.csv"
    if [ "${1:-}" = --write ]; then
        cp "$out/${table}0.csv" "$here/$table.csv"
    else
        cmp "$out/${table}0.csv" "$here/$table.csv"
    fi
done
python3 -B "$here/summary.py"
