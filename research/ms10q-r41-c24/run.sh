#!/bin/sh
set -eu
mkdir -p "${BUILD_ROOT:?}"
d=$(mktemp -d "$BUILD_ROOT/coincident.XXXXXXXX")
r=research/ms10q-r41-c24
git archive 804d1c000cb5558a358d952dff3ab2ce5443309e morphospace > "$d/src.tar"
tar -xf "$d/src.tar" -C "$d"
git show ffb58cd1d96bfe1913b74474b23544be05360848:research/ms10q-r4-c24/seam24.py > "$d/seam24.py"
python3.11 -B "$r/control_stage.py" "$d" "${1-}" "${2-}"
PYTHONPATH="$d:$PWD/tests" python3.11 -B "$r/synthetic.py"
PYTHONPATH="$d:$PWD/tests" python3.11 -B "$r/joined.py"
