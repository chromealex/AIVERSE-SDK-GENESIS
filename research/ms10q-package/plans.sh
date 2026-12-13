#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-package
p="${BUILD_ROOT:?}/input"
mkdir -p "$p/frozen"
for name in __init__ traits animals plants;do
    git show 77740f0bbc9bd9ebfc736ffd95603d822e772306:morphospace/$name.py >"$p/frozen/$name.py"
done
PYTHONPATH="$PWD:$p" python3 -B "$d/plans.py" > "$p/actual.csv"
awk -F, 'NR>1 {k=substr($1,1,3); n[k]++; if ($6!="pass") fail[k]++} END{for(k in n)print k,n[k],fail[k]+0}' "$p/actual.csv"
