#!/bin/sh
set -eu
d=research/ms10q-r3-c4
run=$(mktemp -d "${BUILD_ROOT:?}/r3.XXXXXXXX")
export PYTHONPATH="$PWD/$d:$PWD/research/ms10q-sections-c17:$PWD/tests:$PWD/research/ms10q-package/fixtures:$PWD/research/ms10q-events-package:$PWD"
export RUN="$run"
git archive e12f0e4224912d0190ce4a5df4190d1599948769 research/ms10q-sections-c13 | tar -xf - -C "$run"
git show fba0cb80c9668d7e0b3bbe48522b1dbfec4e5257:research/ms10q-sections-c15/fixtures.py > "$run/c15.py"
export PYTHONPATH="$run:$PYTHONPATH"
python3.11 -B "$d/check.py"
sed 's/import morphospace_sections_s1 as s/import morphospace_sections_s11 as s/' research/ms10q-sections-c17/controls.py > "$run/check17.py"
python3.11 -B "$run/check17.py"
