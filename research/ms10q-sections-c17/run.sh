#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-sections-c17
r=research/ms10q-r2-c17
n="$BUILD_ROOT/r2/native"
p="$n/authoring"
for name in morphospace_sections_s1.py morphospace_boundary.py;do
    case "$name" in
      morphospace_boundary.py) rev=8479b95f ;;
      *) rev=f08e79e0 ;;
    esac
    git show "$rev:tests/$name" | cmp - "$d/$name"
done
test -x "$n/morphospace_0"
test -x "$n/morphospace_1"
for mode in 0 1;do cmp "$n/q1-references-$mode.jsonl" "$r/references-$mode.jsonl";done
export MORPH_NATIVE="$n"
export PYTHONPATH="$p:$p/tests:$p/research/ms10q-package:$PWD/research/ms10q-events-package:$PWD/research/ms10q-package/fixtures"
build="$BUILD_ROOT/s1"
pkg=$(awk -F= '/^_Python3_EXECUTABLE:/{print $2}' "$n/CMakeCache.txt")
cmake -S "$d" -B "$build" "-DEVIDENCE=$PWD/$r" "-DPACKAGE_PY=$pkg" "-DPY=$(command -v python3)" >"$BUILD_ROOT/s1-config.log" 2>&1
ctest --test-dir "$build" -j2 >"$build/tests.log" 2>&1
grep 'tests passed' "$build/tests.log"
