#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-repair-c17
: "${BUILD_ROOT:?external directory required}"
export PYTHONDONTWRITEBYTECODE=1
root=$(python3 -B "$d/stage.py" "$@")
export PYTHONPATH="$BUILD_ROOT/$root:$BUILD_ROOT/$root/tests:$BUILD_ROOT/$root/research/ms10q-package"
python3 -B "$d/isolated.py" "$BUILD_ROOT/$root"
