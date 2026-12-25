#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-fix-package
root=${Q1_ROOT:-$PWD}
export PYTHONPATH="$root:$root/tests:$root/research/ms10q-package"
exec python3 -B "$d/quick.py" "$@"
