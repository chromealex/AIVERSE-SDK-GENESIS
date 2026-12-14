#!/bin/sh
set -eu
cd "$BUILD_ROOT/r4"
export MORPH_NATIVE="$PWD/native"
p="$MORPH_NATIVE/authoring"
export PYTHONPATH="$p:$p/tests:$p/research/ms10q-package:$PWD/research/ms10q-events-package"
mkdir -p admission
cp research/ms10q-relative-c17/audit2.py research/ms10q-events-package/SCHEDULE.json admission/
python3 -B admission/audit2.py admission >admission/counts.json
cmp admission/audit.jsonl.gz research/ms10q-r2-c17/audit.jsonl.gz
