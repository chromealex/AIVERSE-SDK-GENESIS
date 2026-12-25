#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r3-c17
case "$1" in
r2) evidence="$PWD/research/ms10q-r2-c17";;
r3) evidence="$BUILD_ROOT/r3/source";;
*) exit 2;;
esac
n="$BUILD_ROOT/$1/native"
p="$n/authoring"
build="$BUILD_ROOT/r3/pair-$1"
export MORPH_NATIVE="$n"
export PYTHONPATH="$p:$p/tests:$p/research/ms10q-package:$PWD/research/ms10q-events-package:$PWD/research/ms10q-package/fixtures:$PWD/research/ms10q-sections-c17"
pkg=$(awk -F= '/^_Python3_EXECUTABLE:/{print $2}' "$n/CMakeCache.txt")
mkdir -p "$build"
git show c447e308:research/ms10q-r3-c4/morphospace_sections_s11.py >"$build/morphospace_sections_s11.py"
export PYTHONPATH="$PYTHONPATH:$build"
cmake -S "$d" -B "$build" "-DEVIDENCE=$evidence" "-DPACKAGE_PY=$pkg" "-DPY=$(command -v python3)" >"$build/config.log" 2>&1
ctest --test-dir "$build" -j2 >"$build/tests.log" 2>&1
grep 'tests passed' "$build/tests.log"
