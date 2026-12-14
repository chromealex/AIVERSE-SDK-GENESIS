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
case ${1:-all} in
    all) "$PY312" -B "$d/test.py" q1; "$PY312" -B "$d/test.py" r4 ;;
    r4) "$PY312" -B "$d/test.py" r4 ;;
    *) exit 2 ;;
esac
