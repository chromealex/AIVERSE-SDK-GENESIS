#!/bin/sh
set -eu
d=research/ms10q-r3-c4
run=$(mktemp -d "${BUILD_ROOT:?}/r3.XXXXXXXX")
export PYTHONPATH="$PWD/$d:$PWD/research/ms10q-sections-c17:$PWD/tests:$PWD/research/ms10q-package/fixtures:$PWD/research/ms10q-events-package:$PWD"
export RUN="$run"
python3.11 -B "$d/replay.py"
