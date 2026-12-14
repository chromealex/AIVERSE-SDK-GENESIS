"""Check for an unsampled positive interval on the analytic centre line."""
import json
from math import floor
from pathlib import Path
import sys
from morphospace import r4
from morphospace.r4 import field, union
from cases import fixtures
from check import need

report = {r["case"]:r for r in json.loads(Path(sys.argv[1]).read_text())}
for name,plan,probes,_ in fixtures():
    if name not in ("apart","narrow"):
        continue
    primitives = field.prepare(plan)
    cfg = r4.config(primitives)
    sample = union.prepare(primitives)
    levels = report[name]["levels"]
    need(len(levels)==1,"requires one retained scale")
    dx = cfg["step"]*levels[0]
    origin = cfg["origin"][0]
    left,right = [p for p,r in probes[0][2]][1:3]
    x = origin+floor((left-origin)/dx)*dx
    def d(t):
        return sample((t,.0337,0.))[0]
    need(d((left+right)/2)>0,"no true gap")
    print(name,"spacing",dx,"bracket",x,x+dx,"field",d(x),d(x+dx))
    if name=="narrow":
        need(x<left<right<x+dx and d(x)<0 and d(x+dx)<0,"not a hidden positive interval")
    else:
        interior = [x+i*dx for i in range(1,2+int((right-left)/dx)) if left<x+i*dx<right]
        best = max(map(d,interior))
        need(best>0,"resolved control")
        print(name,"maximum sampled clearance",best)
