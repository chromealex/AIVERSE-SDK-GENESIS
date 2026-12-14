#!/bin/sh
set -eu
: "${BUILD_ROOT:?}" "${PY312:?}" "${MORPH_NATIVE:?}"
d=research/ms10q-r4-c3
tmp=$(mktemp -d "$BUILD_ROOT/replay.XXXXXXXX")
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace | tar xf - -C "$tmp"
mkdir -p "$tmp/morphospace/r4"
while read -r rev module; do
    file=morphospace/r4/$module.py
    git show "$rev:$file" > "$tmp/$file"
done < "$d/pins.txt"
export PYTHONPATH="$tmp:$PWD/tests" PYTHONDONTWRITEBYTECODE=1
if test "${1:-all}" != early; then
    git show e07733912c66c909793f4c527ddfd26bccb855a4:morphospace/r4/union.py > "$tmp/morphospace/r4/union.py"
fi
git show 97e4e488cb4ec875c3d638a691251e3610cac67a:research/ms10q-r4-c5/check.py > "$tmp/fixture5.py"
case ${1:-all} in
    all) for test in q1 analytic bicone; do "$PY312" -B "$d/test.py" "$test"; done; "$PY312" -B "$d/test.py" r4 ;;
    analytic|bicone|q1) "$PY312" -B "$d/test.py" "$1" ;;
    early|r4) "$PY312" -B "$d/test.py" r4 ;;
    *) exit 2 ;;
esac
