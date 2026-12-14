#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
export PYTHONPATH="$PWD:$PWD/tests:$PWD/research/ms10q-package"
for mode in control frozen; do
    echo "$mode"
    python3.11 -B research/ms10q-r41-c15/runner.py "$mode"
done
python3.10 -B research/ms10q-r41-c15/replay.py
