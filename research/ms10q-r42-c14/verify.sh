#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r42-c14
python3 -B "$d/test.py"
python3 -B "$d/fast.py"
case "${1:-live}" in
  archive) exit 0 ;;
  live) : "${BUILD_ROOT:?external build directory required}" ;;
  *) exit 2 ;;
esac
out=$(mktemp "$BUILD_ROOT/report.XXXXXXXX")
trap 'rm -f "$out"' EXIT
python3 -B "$d/run.py" > "$out"
cmp "$out" "$d/results.json"
