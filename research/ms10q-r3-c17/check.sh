#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r3-c17
s="$BUILD_ROOT/r3/source"
n="$BUILD_ROOT/r3/native"
for mode in 0 1; do
    f="$n/q1-references-$mode.jsonl"
    test "$(wc -l < "$f")" -eq 28
    cp "$f" "$s/references-$mode.jsonl"
done
test "$(wc -l < "$s/mid.jsonl")" -eq 364
sh "$d/paired.sh" r3
export MORPH_NATIVE="$n"
export PYTHONPATH="$n/authoring:$n/authoring/tests"
pkg=$(awk -F= '/^_Python3_EXECUTABLE:/{print $2}' "$n/CMakeCache.txt")
"$pkg" -B research/ms10q-r2-c17/arch.py "$s/references-0.jsonl" >"$s/platform.json"
