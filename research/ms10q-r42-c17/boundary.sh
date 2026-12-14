#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
s="$BUILD_ROOT/r42"
git archive 94b6acf7 research/ms10q-r42-c15 |tar -xf - -C "$s"
export PYTHONPATH="$PWD:$PWD/tests:$PWD/research/ms10q-package"
for script in cases check synthetic; do
    python3 -B "$s/research/ms10q-r42-c15/$script.py"
done
