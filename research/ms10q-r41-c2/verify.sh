#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r41-c2
: "${BUILD_ROOT:?external build directory required}"
mkdir -p "$BUILD_ROOT"
export PYTHONDONTWRITEBYTECODE=1 GIT_NO_LAZY_FETCH=1
BUILD_ROOT=$(mktemp -d "$BUILD_ROOT/c2.XXXXXXXX")
export BUILD_ROOT
python3.11 -B research/ms10q-r4-c23/stage.py
m="$BUILD_ROOT/r4/morphospace/r4"
export PYTHONPATH="$BUILD_ROOT/r4"
mv "$m/refine.py" "$m/frozen.py"
cp morphospace/r4/refine.py "$m/refine.py"
if [ "$#" -eq 2 ]; then
    git show "$2:morphospace/r4/tree.py" > "$m/tree.py"
fi
if [ "$#" -ge 1 ]; then
    git show "$1:morphospace/r4/extract.py" > "$m/extract.py"
fi
git show 560a38d228cf65481e418e44923d958e4eee1633:research/ms10q-r4-c2/test_refine.py > "$BUILD_ROOT/old.py"
python3.11 -B "$BUILD_ROOT/old.py"
python3.11 -B "$d/axial.py"
