#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r41-c14
python3 -B "$d/test.py"
: "${BUILD_ROOT:?external build directory required}"
python3 -B "$d/run.py" | cmp - "$d/results.json"
