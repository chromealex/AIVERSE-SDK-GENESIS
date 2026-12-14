#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/morphospace10-integration
export PYTHONPATH="$PWD:$PWD/tests:$PWD/$d"
python3 -B - "$d" <<'CHECK'
from pathlib import Path
import csv,sys
from sweep import sample
rows=list(csv.reader((Path(sys.argv[1])/"results/extra.csv").open()))[1:]
if len(rows)!=24:
    raise ValueError("coverage")
for row in rows:
    a,b,t=row[:3]
    if list(map(str,sample((a,b,float(t)))))!=row:
        raise ValueError("additional guard")
print("24 supplementary guards passed")
CHECK
