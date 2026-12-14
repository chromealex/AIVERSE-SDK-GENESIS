#!/usr/bin/env bash
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
h=research/ms10q-r41-c1
: "${BUILD_ROOT:?use external build root}"
mkdir -p "$BUILD_ROOT"
d=$(mktemp -d "$BUILD_ROOT/c1.XXXXXXXX")
export PYTHONPATH="$d" PYTHONDONTWRITEBYTECODE=1 TMPDIR="$d"
unset PYTHONOPTIMIZE
base=804d1c000cb5558a358d952dff3ab2ce5443309e
git archive "$base" 'morphospace/*.py' | tar -xf - -C "$d"
git show 1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0:morphospace/r4/tree.py > "$d/legacy.py"
git show 560a38d228cf65481e418e44923d958e4eee1633:morphospace/r4/refine.py > "$d/oldrule.py"
git show afcb89c9c0d4eb67274864f8ed5f16acf065d85e:morphospace/r4/refine.py > "$d/morphospace/r4/refine.py"
git show 0f0e564bb5a19f90acc805c68fcc3be5ca968541:morphospace/r4/extract.py > "$d/morphospace/r4/extract.py"
git show c4d85e082c7330b2c6a12dafb2de27aa9dd0a215:morphospace/r4/field.py > "$d/morphospace/r4/field.py"
cp morphospace/r4/tree.py "$d/morphospace/r4/"
for seed in 1 2; do
    PYTHONHASHSEED=$seed python3 -B "$h/check.py" > "$d/$seed.csv"
done
cmp "$d/1.csv" "$d/2.csv"
cat "$d/1.csv"
if test -f "$h/results.csv"; then cmp "$d/1.csv" "$h/results.csv"; fi
