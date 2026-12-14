#!/bin/sh
set -eu
d=research/ms10q-relative-c17
root=$1
cp "$d/native.py" "$d/CMakeLists.txt" "$root/"
export PYTHONPATH="$root:$root/tests:$root/research/ms10q-events-package"
cmake -S "$root" -B "$root/test" "-DPY=$(command -v python3)" >"$root/config.log" 2>&1
ctest --test-dir "$root/test" >"$root/test.log" 2>&1
grep -E 'Passed|tests passed' "$root/test.log"
