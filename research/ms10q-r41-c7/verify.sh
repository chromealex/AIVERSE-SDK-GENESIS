#!/bin/sh
set -eu
d=research/ms10q-r41-c7
export PYTHONPATH=.
: "${BUILD_ROOT:?use a dedicated external directory}"
mkdir -p "$BUILD_ROOT"
for s in 1 2; do
  export PYTHONHASHSEED=$s
  python3.10 -B "$d/check.py" > "$BUILD_ROOT/control-$s"
  cmp "$d/control.txt" "$BUILD_ROOT/control-$s"
  python3.10 -B "$d/check.py" "$d/pair.json" > "$BUILD_ROOT/pair-$s"
  cmp "$d/pair.txt" "$BUILD_ROOT/pair-$s"
done
echo "synthetic repeat matched"
if [ "$#" = 0 ]; then exit 0; fi
freeze=$1
src=research/ms10q-r41-c23
git cat-file -e "$freeze:$src/FREEZE.md"
for file in stage.py pins.json; do
  git show "$freeze:$src/$file" > "$BUILD_ROOT/$file"
done
python3.10 -B "$BUILD_ROOT/stage.py"
export PYTHONPATH="$BUILD_ROOT/r41:$BUILD_ROOT/r41/tests"
for s in 1 2; do
  PYTHONHASHSEED=$s python3.10 -B "$d/replay.py" "$freeze" > "$BUILD_ROOT/edges-$s"
done
cmp "$BUILD_ROOT/edges-1" "$BUILD_ROOT/edges-2"
cat "$BUILD_ROOT/edges-1"
tail -1 "$d/results.txt" | cmp - "$BUILD_ROOT/edges-1"
