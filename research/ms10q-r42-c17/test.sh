#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r42-c17
s="$BUILD_ROOT/r42"
cmake -S "$d" -B "$s/check" "-DPY=$(command -v python3)" "-DSTAGE=$s" >"$s/check-config.log" 2>&1
ctest --test-dir "$s/check" >"$s/check.log" 2>&1
