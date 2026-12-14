#!/bin/sh
set -eu
d=research/ms10q-r3-c4
run=$(mktemp -d "${BUILD_ROOT:?}/r3.XXXXXXXX")
export PYTHONPATH="$PWD/$d:$PWD/research/ms10q-sections-c17:$PWD/tests:$PWD/research/ms10q-package/fixtures:$PWD/research/ms10q-events-package:$PWD"
export RUN="$run"
git archive d43701faa54ced9a45a6f7609f1480666c2ebdd5 research/ms10q-r3-c15 | tar -xf - -C "$run"
export PYTHONPATH="$run/research/ms10q-r3-c15:$PYTHONPATH"
python3.11 -B -c 'import synthetic, morphospace_sections_s11 as s; synthetic.run(s)'
git show 404b417fb0392b22781166851b5ec3dfb2b680a2:research/ms10q-r3-c24/cuts.py > "$run/cuts.py"
PYTHONPATH="$run:$PYTHONPATH" python3.11 -B "$d/independent.py"
