#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r41-c11
: "${BUILD_ROOT:?external build directory}"
mkdir -p "$BUILD_ROOT"
case "$(cd "$BUILD_ROOT" && pwd -P)/" in "$(pwd -P)/"*) exit 2 ;; esac
dest=$BUILD_ROOT
BUILD_ROOT=$(mktemp -d "$BUILD_ROOT/frozen.XXXXXXXX")
export BUILD_ROOT
pin=25818cdad49175161173401d4ef7d0563a60438e
owner=research/ms10q-r41-c23
for file in stage.py pins.json FREEZE.md; do
    git show "$pin:$owner/$file" > "$BUILD_ROOT/$file"
done
for file in stage.py pins.json; do
    hash=$(shasum -a 256 "$BUILD_ROOT/$file" | cut -d' ' -f1)
    grep -Fq "$owner/$file $hash" "$BUILD_ROOT/FREEZE.md"
done
python3 -B "$BUILD_ROOT/stage.py"
cp morphospace/r4/search_cost.py "$BUILD_ROOT/r41/morphospace/r4/"
export PYTHONPATH="$BUILD_ROOT/r41:$BUILD_ROOT/r41/tests"
for seed in 1 2; do
    PYTHONHASHSEED=$seed python3 -B "$d/frozen.py" "$BUILD_ROOT/out$seed.json"
    cp "$BUILD_ROOT/out$seed.json" "$dest/out$seed.json"
done
python3 -B "$d/aggregate.py" "$dest"
