#!/bin/sh
set -eu
export PYTHONDONTWRITEBYTECODE=1
d=research/cohort-reconciliation
python3 "$d/test_synthetic.py"
python3 "$d/carbon/test_oracle.py"
python3 "$d/carbon/fixtures.py"
python3 "$d/carbon/multi.py"
python3 "$d/convergence/check.py"
case "${1:-}" in
  --tables)
    python3 "$d/discrete/check.py" "$d/native.csv"
    python3 "$d/replay.py"
    ;;
  "")
    : "${COLD_ROOT:?Published GENESIS checkout}" "${BUILD_ROOT:?External build}" "${AIVERSE_ROOT:?Pinned AIVERSE}"
    python3 -B -c "import sys;sys.path.insert(0,'$d');import capture;capture.validate()"
    ctest --test-dir "$BUILD_ROOT/native" --output-on-failure
    (cd "$COLD_ROOT" && python3 tests/check_cold_cohorts.py "$BUILD_ROOT/native")
    python3 "$d/capture.py"
    python3 "$d/ledger.py"
    sh "$d/discrete/verify.sh" "$d/native.csv"
    python3 "$d/replay.py" --published
    ;;
  *) echo "usage: sh $d/verify.sh [--tables]" >&2; exit 2 ;;
esac
python3 "$d/rounding.py"
python3 "$d/matched.py"
python3 "$d/test_recorded.py"
python3 "$d/timeline.py"
echo "Cohort comparison verified"
