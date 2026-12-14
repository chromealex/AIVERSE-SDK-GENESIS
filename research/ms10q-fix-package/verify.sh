#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-fix-package
: "${BUILD_ROOT:?dedicated external directory}" "${AIVERSE_ROOT:?pinned engine}"
mkdir -p "$BUILD_ROOT"
export PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$PWD:$PWD/tests:$PWD/research/ms10q-package"
python3 -B "$d/pins.py"
rc=0
# A failing acceptance test must not hide the rest of the matrix.
sh research/morphospace10-integration/build.sh || rc=$?
case $rc in 0|8) ;; *) exit "$rc" ;; esac
n="$BUILD_ROOT/native"
grep -E 'Passed|\*\*\*Failed|tests passed' "$n/tests.log" >"$BUILD_ROOT/ctest.txt"
python3 -B "$d/compare.py" "$n" >"$BUILD_ROOT/counts.json"
cat "$BUILD_ROOT/counts.json"
python3 -B research/morphospace10-integration/wire.py
python3 -B research/morphospace10-integration/transition_check.py "$BUILD_ROOT/grid.csv"
cmp "$BUILD_ROOT/grid.csv" research/morphospace10-integration/results/grid.csv
exit "$rc"
