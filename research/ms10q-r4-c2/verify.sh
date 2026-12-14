#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r4-c2
: "${BUILD_ROOT:?external build directory required}"
out=$(mktemp -d "$BUILD_ROOT/r4c2.XXXXXXXX")
export PYTHONDONTWRITEBYTECODE=1 PYTHONPATH="$out"
mkdir -p "$out/morphospace/r4"
cp morphospace/*.py "$out/morphospace/"
cp morphospace/r4/refine.py "$out/morphospace/r4/"
stage() { git show "$1:morphospace/r4/$2.py" > "$out/morphospace/r4/$2.py"; }
stage b8dfa9c59e340b9f83cf07418d48de37f3808f03 __init__
stage 1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0 tree
stage c4d85e082c7330b2c6a12dafb2de27aa9dd0a215 field
stage a72b9dc875d5506e3b87bf96513d5ea9323abfb3 union
python3.11 -B "$d/smoke.py"
python3.11 -B "$d/test_refine.py"
