#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-package
export PYTHONPATH="$PWD:$PWD/tests"
export PYTHONDONTWRITEBYTECODE=1
case "${1:-}" in
  --audit)
    python3 -B "$d/review.py" "$d/grid-162885b4.jsonl.gz" "$d/grid-92984eba.jsonl.gz" "$d/grid-c6133e43.jsonl.gz"
    exit ;;
  ""|--grid) ;;
  *) exit 2 ;;
esac
: "${BUILD_ROOT:?external build root}" "${AIVERSE_ROOT:?pinned engine}"
n="$BUILD_ROOT/native"
python3 -B "$d/review.py"
sh "$d/plans.sh"
gzip -dc "$d/plans.csv.gz" | cmp - "$BUILD_ROOT/input/actual.csv"
# Build errors are terminal. Preserve failed acceptance results for inspection.
status=0
sh research/morphospace10-integration/build.sh || status=$?
if test "$status" -ne 0; then
    test "$status" -eq 8 || exit "$status"
    grep -E 'Passed|\*\*\*Failed|tests passed' "$n/tests.log"
fi
python3 -B research/morphospace10-integration/wire.py
python3 -B research/morphospace10-integration/transition_check.py "$BUILD_ROOT/grid.csv"
cmp "$BUILD_ROOT/grid.csv" research/morphospace10-integration/results/grid.csv
python3 -B "$d/fixtures/check.py" > "$BUILD_ROOT/negative.csv"
cmp "$d/negative.csv" "$BUILD_ROOT/negative.csv"
cmp "$n/q1-references-0.jsonl" "$n/q1-references-1.jsonl"
cmp "$n/q1-control-0.jsonl" "$n/q1-control-1.jsonl"
if test "${1:-}" = --grid; then
    python3 -B "$d/grid.py" "$BUILD_ROOT/grid.jsonl"
    python3 -B "$d/review.py" "$BUILD_ROOT/grid.jsonl"
    gzip -dc "$d/grid-c6133e43.jsonl.gz" | cmp - "$BUILD_ROOT/grid.jsonl"
fi
exit "$status"
