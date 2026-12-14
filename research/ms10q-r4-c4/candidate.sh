#!/bin/sh
set -eu
d=research/ms10q-r4-c4
run=$(mktemp -d "${BUILD_ROOT:?}/r4c4.XXXXXXXX")
export RUN="$run"
git archive e12f0e4224912d0190ce4a5df4190d1599948769 research/ms10q-sections-c13 | tar -xf - -C "$run"
for f in check morphospace_sections_s11; do
    git show "c447e308e51bc03855e5ff85c622729d30e8c68c:research/ms10q-r3-c4/$f.py" > "$run/$f.py"
done
git show fba0cb80c9668d7e0b3bbe48522b1dbfec4e5257:research/ms10q-sections-c15/fixtures.py > "$run/c15.py"
export PYTHONPATH="$run:$PWD/$d:$PWD/research/ms10q-sections-c17:$PWD/tests:$PWD/research/ms10q-events-package:$PWD"
python3.11 -B "$run/check.py"
python3.11 -B "$d/controls.py"
root=$PWD
export BUILD_ROOT="$run"
mkdir "$run/stage"
git archive 35cca8e9a265993a49dbd00c06dfd8561cc1a9f1 morphospace/r4 research/ms10q-r4-c23 | tar -xf - -C "$run/stage"
(
    export GIT_DIR="$(git rev-parse --absolute-git-dir)"
    cd "$run/stage"
    python3.11 -B research/ms10q-r4-c23/stage.py
)
export PYTHONPATH="$run/r4:$run/r4/tests:$root/$d:$root/research/ms10q-events-package"
python3.11 -B "$d/candidate.py"
