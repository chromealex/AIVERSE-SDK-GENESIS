#!/bin/sh
set -eu
: "${BUILD_ROOT:?use external dedicated build directory}"
d=research/ms10q-r41-c20
mkdir -p "$BUILD_ROOT"
dst=$(mktemp -d "$BUILD_ROOT/c20.XXXXXXXX")
git archive 804d1c000cb5558a358d952dff3ab2ce5443309e morphospace | tar xf - -C "$dst"
git show 997392c2675c4f3fe136ab3e354ab833330d89ba:research/ms10q-r4-c20/check.py > "$dst/check.py"
python3 -B "$d/stage.py" "$dst" "$@"
export PYTHONPATH="$dst"
rc=0
for seed in 1 2; do
    PYTHONHASHSEED=$seed python3 -B "$d/audit.py" "$dst/table$seed.json" || {
        rc=$?
        test "$rc" = 1 && test -f "$dst/table$seed.json" || exit 2
    }
done
cmp "$dst/table1.json" "$dst/table2.json" || exit 2
cp "$dst/table1.json" "$BUILD_ROOT/result.json"
exit "$rc"
