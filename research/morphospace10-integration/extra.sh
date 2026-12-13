#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/morphospace10-integration
p="$BUILD_ROOT/extra"
mkdir -p "$p"
git show a8b723a7a4218c727bce509b9443a7914767671f:morphospace/transitions.py > "$p/events.py"
export PYTHONPATH="$PWD:$PWD/tests:$PWD/$d"
python3 -B - "$p" <<'PY'
from pathlib import Path
import itertools,sys,csv
from morphospace import transitions
from sweep import REF, sample, COLS
p=Path(sys.argv[1])
ctx={"__package__":"morphospace"}
exec(compile((p/"events.py").read_bytes(),"events.py","exec"),ctx)
count=errors=0
with (p/"extra.csv").open("w") as f:
    writer=csv.writer(f,lineterminator="\n")
    writer.writerow(COLS)
    for a,b in itertools.combinations(REF,2):
        x,y=REF[a],REF[b]
        ts=set(ctx["samples"](x,y))-set(transitions.samples(x,y))
        for t in sorted(ts):
            if transitions.interpolate(x,y,t)!=ctx["interpolate"](x,y,t):
                raise ValueError("unexpected path change")
            row=sample((a,b,t))
            writer.writerow(row)
            f.flush()
            count+=1
            errors+=row[3]!="pass"
print(count,"additional samples",errors,"failures")
sys.exit(int(bool(errors)))
PY
