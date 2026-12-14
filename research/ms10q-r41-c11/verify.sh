#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r41-c11
if test "${1:-}" = --replay; then
    sh "$d/run.sh"
    set -- "$BUILD_ROOT/runs.jsonl"
fi
PYTHONPATH=. python3 -B "$d/verify.py" "$@"
