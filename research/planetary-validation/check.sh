#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?}" "${AIVERSE_ROOT:?}"
export PYTHONDONTWRITEBYTECODE=1
sh compile.sh
sh inner/check.sh
python3 -B outer/check.py
(cd exo && sh check.sh)
python3 -B audit.py "$@"
python3 -B graph.py
python3 -B -m unittest -v test_audit
