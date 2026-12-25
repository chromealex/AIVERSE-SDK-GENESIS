"""Report finite sample coverage and the C25 five-percent AABB diagnostic."""
import csv
from collections import defaultdict
import itertools
import json
from pathlib import Path
import math
import sys
import morphospace as m
from morphospace import transitions


def summarize(path, dest):
    refs={p.stem:m.read(p) for p in sorted((Path(m.__file__).parent/"references").glob("*.json"))}
    dataset=defaultdict(dict)
    failed=[]
    total=0
    with path.open() as f:
        for r in csv.DictReader(f):
            key=r["left"],r["right"]
            t=float(r["t"])
            if t in dataset[key]:
                raise ValueError("duplicate")
            dataset[key][t]=r
            if r["stage"]!="pass":
                failed.append([*key,t,r["stage"]])
            total+=1
    jumps=[]
    with (dest/"pairs.csv").open("w") as f:
        out=csv.writer(f,lineterminator="\n")
        out.writerow(["left","right","samples","events","failed","components_max",
                      "max_jump_ratio","jumps_gt_5pct","max_jump_at","midpoint_sha256"])
        for a,b in itertools.combinations(refs,2):
            rows=dataset[a,b]
            x,y=refs[a],refs[b]
            if sorted(rows)!=transitions.samples(x,y):
                raise ValueError("missing samples")
            events=transitions.events(x,y)
            ratios=[]
            for t in events:
                keys=[round(t+d,14) for d in (-1e-6,0.,1e-6) if 0<=t+d<=1]
                for i,j in zip(keys,keys[1:]):
                    if any(rows[k]["stage"]!="pass" for k in (i,j)):
                        continue
                    u,v=(json.loads(rows[k]["bounds"]) for k in (i,j))
                    diag=max(math.sqrt(sum((hi-lo)**2 for lo,hi in box)) for box in (u,v))
                    delta=max(abs(l-r) for p,q in zip(u,v) for l,r in zip(p,q))/diag
                    ratios.append((delta,t))
            peak,where=max(ratios,default=(0,None))
            flagged={t for d,t in ratios if d>.05}
            if flagged:
                jumps.append((a,b,len(flagged)))
            out.writerow([a,b,len(rows),len(events),
                          sum(r["stage"]!="pass" for r in rows.values()),
                          max((int(r["components"]) for r in rows.values() if r["components"]),default=0),
                          peak,len(flagged),where,rows[.5]["sha256"]])
    (dest/"failures.json").write_text(json.dumps(failed,indent=2)+"\n")
    print("sampled",total,"pairs",len(dataset),"failed",len(failed),
          "jump pairs",len(jumps),"jump events",sum(n for _,_,n in jumps))
    if len(dataset)!=91 or failed:
        raise ValueError("stage incomplete")


if __name__=="__main__":
    summarize(Path(sys.argv[1]),Path(sys.argv[2]))
