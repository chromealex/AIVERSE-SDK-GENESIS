#!/bin/sh
set -eu
mkdir -p "${BUILD_ROOT:?}"
d=$(mktemp -d "${BUILD_ROOT:?}/seam24.XXXXXXXX")
r=research/ms10q-r4-c24
git show 1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0:morphospace/r4/tree.py > "$d/tree.py"
git show 4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5:morphospace/r4/extract.py > "$d/extract.py"
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace > "$d/src.tar"
tar -xf "$d/src.tar" -C "$d"
mkdir -p "$d/morphospace/r4"
git show 1a30c1c5e6715ed628a2d2ef6daa843130738243:morphospace/r4/attribution.py > "$d/morphospace/r4/attribution.py"
export PYTHONPATH="$d:$PWD/tests"
python3.11 -B "$r/controls.py"
python3.11 -B "$r/analytic.py"
