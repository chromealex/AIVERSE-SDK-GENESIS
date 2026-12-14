#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r4-c8
export PYTHONPATH=.:tests
for hash in 0 17; do
    export PYTHONHASHSEED=$hash
    for target in check assembly; do
        report=$(python3 -B "$d/$target.py")
        printf '%s\n' "$report" | diff -u "$d/$target.txt" -
    done
    echo "R4 synthetic replay $hash matched"
done
