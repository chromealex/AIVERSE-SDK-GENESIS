#!/bin/sh
set -eu
export PYTHONDONTWRITEBYTECODE=1
d=research/population-physics
case "${1:-}" in
  --tables) sh research/population-resolution/verify.sh --tables ;;
  "")
    : "${AIVERSE_ROOT:?Set AIVERSE_ROOT}" "${BUILD_ROOT:?Set BUILD_ROOT}"
    sh research/population-resolution/verify.sh
    python3 tests/check_radiation_population.py "$BUILD_ROOT/native"
    python3 "$d/extract.py" "$BUILD_ROOT/native"
    ;;
  *) echo "usage: sh $d/verify.sh [--tables]" >&2; exit 2 ;;
esac
python3 "$d/earth/benchmark.py"
python3 "$d/earth/test_benchmark.py"
python3 "$d/transport/check.py"
python3 "$d/stochastic/check.py"
python3 "$d/test_budget.py"
python3 "$d/grid.py"
python3 "$d/conditional.py"
python3 "$d/units.py"
python3 "$d/plots.py"
echo "Population physics verified"
