#!/bin/sh
set -eu
d=research/ms10q-r4-c4
run=$(mktemp -d "${BUILD_ROOT:?}/r4c4.XXXXXXXX")
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace | tar -xf - -C "$run"
mkdir "$run/morphospace/r4"
while read -r rev module; do
    git show "$rev:morphospace/r4/$module.py" > "$run/morphospace/r4/$module.py"
done < "$d/synthetic.pins"
git show c447e308e51bc03855e5ff85c622729d30e8c68c:research/ms10q-r3-c4/morphospace_sections_s11.py > "$run/morphospace_sections_s11.py"
export PYTHONPATH="$run:$PWD/research/ms10q-sections-c17:$PWD/tests"
python3.11 -B "$d/synthetic.py"
