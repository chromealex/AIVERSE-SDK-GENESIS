#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r4-c9
for seed in 0 42
do
    PYTHONHASHSEED=$seed python3.11 -B "$d/verify.py" | cmp - "$d/results.json"
done
echo "C9 synthetic geometry and signed-field checks passed twice"
python3.11 -B "$d/frozen.py" | cmp - "$d/frozen.json"
