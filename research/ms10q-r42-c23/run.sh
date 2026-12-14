#!/bin/sh
set -eu
d=research/ms10q-r42-c23
: "${BUILD_ROOT:?external build directory required}"
python3 -B "$d/assemble.py"
case "$1" in
  synthetic) jobs=analytic ;;
  frozen) jobs="r41 r42" ;;
  *) exit 2 ;;
esac
for s in 1 2; do
  export PYTHONHASHSEED=$s
  for job in $jobs; do
    dest="$BUILD_ROOT/$job-$s.jsonl"
    if test "$job" = analytic; then
      PYTHONPATH="$BUILD_ROOT/r42:$BUILD_ROOT/r42/tests" python3 -B "$d/analytic.py" > "$dest"
    else
      PYTHONPATH="$BUILD_ROOT/$job:$BUILD_ROOT/$job/tests" python3 -B "$d/measure.py" "$job" > "$dest"
    fi
  done
done
for job in $jobs; do
  cmp "$BUILD_ROOT/$job-1.jsonl" "$BUILD_ROOT/$job-2.jsonl"
  echo "$job replay matched"
done
if test "$1" = frozen; then
  python3 -B "$d/compare.py"
fi
