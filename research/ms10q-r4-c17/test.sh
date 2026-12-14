#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r4-c17
s="$BUILD_ROOT/r4"
export R4_LOCK="$s/lock.json" MORPH_NATIVE="$s/native"
p="$MORPH_NATIVE/authoring"
export PYTHONPATH="$p:$p/tests:$p/research/ms10q-package:$s/research/ms10q-events-package:$s"
cmake -S "$d" -B "$s/check" "-DPY=$(command -v python3)" "-DSTAGE=$s" >"$s/check-config.log" 2>&1
ctest --test-dir "$s/check" >"$s/check.log" 2>&1
