#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r41-c17
s="$BUILD_ROOT/r41"
sh "$d/run.sh" r41
cmake -S "$d" -B "$s/check" "-DPY=$(command -v python3)" "-DSTAGE=$BUILD_ROOT" >"$s/check-config.log" 2>&1
ctest --test-dir "$s/check" >"$s/check.log" 2>&1
