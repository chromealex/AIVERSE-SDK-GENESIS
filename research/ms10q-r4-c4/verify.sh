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
if test "${1:-}" = control; then
    python3.11 -B "$d/control_r2.py"
fi
