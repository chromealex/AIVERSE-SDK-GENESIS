#!/usr/bin/env bash
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
h=research/ms10q-r41-c1
: "${BUILD_ROOT:?use external build root}"
mkdir -p "$BUILD_ROOT"
export BUILD_ROOT=$(mktemp -d "$BUILD_ROOT/observer.XXXXXXXX")
export PYTHONDONTWRITEBYTECODE=1 TMPDIR="$BUILD_ROOT" PYTHONHASHSEED=1
unset PYTHONOPTIMIZE
for f in stage.py pins.json probe.py; do
    git show 25818cdad49175161173401d4ef7d0563a60438e:research/ms10q-r41-c23/$f > "$BUILD_ROOT/$f"
done
python3 -B "$BUILD_ROOT/stage.py"
cp morphospace/r4/tree.py "$BUILD_ROOT/observer.py"
export PYTHONPATH="$BUILD_ROOT/r41:$BUILD_ROOT/r41/tests:$BUILD_ROOT"
python3 -B "$h/observe.py" > "$BUILD_ROOT/summary.json"
cat "$BUILD_ROOT/summary.json"
if test -f "$h/summary.json"; then cmp "$BUILD_ROOT/summary.json" "$h/summary.json"; fi
