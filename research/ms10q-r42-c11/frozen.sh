#!/bin/sh
set -eu
D=research/ms10q-r42-c11
pin=a671a602201e57dca8bfc03adfbf071d0acd683f
mkdir -p "${BUILD_ROOT:?}"
work=$(mktemp -d "$BUILD_ROOT/frozen.XXXXXXXX")
export BUILD_ROOT="$work"
git archive "$pin" research/ms10q-r41-c23 research/ms10q-r42-c23 | tar -xf - -C "$work"
python3 -B "$work/research/ms10q-r42-c23/assemble.py"
for seed in 1 2; do
    for v in r41 r42; do
        PYTHONHASHSEED=$seed PYTHONPATH="$work/$v:$work/$v/tests" python3 -B "$D/replay.py" "$v" > "$work/$v-$seed"
    done
    python3 -B "$D/report.py" "$work/r41-$seed" "$work/r42-$seed" > "$work/result-$seed"
done
for v in r41 r42 result; do cmp -s "$work/$v-1" "$work/$v-2"; done
cat "$work/result-1"
if test -f "$D/result.json"; then cmp -s "$work/result-1" "$D/result.json"; fi
