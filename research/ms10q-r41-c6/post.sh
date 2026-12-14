#!/bin/sh
set -eu
cd "$(git rev-parse --show-toplevel)"
: "${BUILD_ROOT:?set external BUILD_ROOT}"
mkdir -p "$BUILD_ROOT"
export BUILD_ROOT=$(mktemp -d "$BUILD_ROOT/c6post.XXXXXX")
d=research/ms10q-r41-c6
rev=25818cdad49175161173401d4ef7d0563a60438e
for f in stage.py pins.json FREEZE.md; do
    git show "${rev}:research/ms10q-r41-c23/$f" > "$BUILD_ROOT/$f"
done
for f in stage.py pins.json; do
    grep -q "$(shasum -a 256 "$BUILD_ROOT/$f" |cut -d' ' -f1)" "$BUILD_ROOT/FREEZE.md"
done
git show 27cd1c1801bdb2437ca95818cca703b05f906601:research/ms10q-r41-c25/proof.py > "$BUILD_ROOT/proof.py"
export PYTHONPATH="$BUILD_ROOT/r41:$BUILD_ROOT/r41/tests:$BUILD_ROOT" PYTHONDONTWRITEBYTECODE=1
python3.10 -B "$BUILD_ROOT/stage.py"
for s in 1 2; do
    PYTHONHASHSEED=$s python3.10 -B "$d/post.py" > "$BUILD_ROOT/out-$s"
done
cmp "$BUILD_ROOT/out-1" "$BUILD_ROOT/out-2"
cat "$BUILD_ROOT/out-1"
cmp "$BUILD_ROOT/out-1" "$d/contact.json"
