#!/bin/sh
set -eu
cd "$BUILD_ROOT/r3/source"
export MORPH_NATIVE="$BUILD_ROOT/r3/native"
export PYTHONPATH="$PWD:$PWD/tests:$PWD/research/ms10q-package:$PWD/research/ms10q-events-package"
test -x "$MORPH_NATIVE/morphospace_1"
python3 -B audit2.py . >audit.json
cmp audit.jsonl.gz research/ms10q-r2-c17/audit.jsonl.gz
rc=0
python3 -B mid2.py mid.jsonl >mid.log || rc=$?
test "$(wc -l < mid.jsonl)" -eq 364
python3 -B repeat.py >repeat.json
exit "$rc"
