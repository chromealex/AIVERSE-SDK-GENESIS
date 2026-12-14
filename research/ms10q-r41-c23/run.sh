#!/bin/sh
set -eu
d=research/ms10q-r41-c23
: "${BUILD_ROOT:?external build directory required}"
export PYTHONPATH="$BUILD_ROOT/r41:$BUILD_ROOT/r41/tests"
python3 -B "$d/stage.py"
case "$1" in
  synthetic) script=synthetic ;;
  frozen) script=probe ;;
  *) exit 2 ;;
esac
for s in 1 2; do
  PYTHONHASHSEED=$s python3 -B "$d/$script.py" > "$BUILD_ROOT/$script-$s.jsonl"
done
cmp "$BUILD_ROOT/$script-1.jsonl" "$BUILD_ROOT/$script-2.jsonl"
echo "$script replay matched"
