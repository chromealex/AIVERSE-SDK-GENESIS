#!/bin/sh
set -eu
here=research/radiative-benchmark
export PYTHONDONTWRITEBYTECODE=1
python3 "$here/benchmark.py" --tables-only
python3 "$here/ice/check.py"
python3 "$here/vapor/check.py"
if [ "${1:-}" = --tables-only ]; then exit 0; fi
: "${BUILD_ROOT:?Set BUILD_ROOT}" "${AIVERSE_ROOT:?Set AIVERSE_ROOT}"
python3 "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native
python3 "$here/ice/check.py" --verify-history
python3 "$here/benchmark.py"
python3 "$here/check_sources.py" "${NASA_CACHE:-$BUILD_ROOT/radiative-docs}" "$@"
python3 "$here/skin/run.py" "${SKIN_CACHE:-$BUILD_ROOT/skin-run}" "$@"
