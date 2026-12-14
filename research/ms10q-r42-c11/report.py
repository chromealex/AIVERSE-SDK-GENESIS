import sys
from collections import Counter
import json
import hashlib

counts, total, peak, reasons, before = (Counter() for _ in range(5))
groups = {"overlap":[], "unknown":[]}
blocked = jobs = changed = 0
with open(sys.argv[1]) as old, open(sys.argv[2]) as new:
    for a,b in zip(map(json.loads,old),map(json.loads,new),strict=True):
        assert a["plan"] == b["plan"]
        jobs += 1
        blocked += any(e["kind"]!="overlap" for e in b["edges"])
        for x,y in zip(a["edges"],b["edges"],strict=True):
            assert x["pair"] == y["pair"]
            before[x["kind"]] += 1
            counts[x["kind"]+"_"+y["kind"]] += 1
            cost = y["cost"]
            reasons[cost["reason"]] += 1
            for k,v in cost.items():
                if type(v) is int:
                    if k not in ("peakDepth","peakQueue"):
                        total[k] += v
                    peak[k] = max(peak[k],v)
            item = dict(previous=x["kind"],current=y["kind"],proof=y["proof"])
            if x["kind"]==y["kind"]=="overlap":
                item["sameWitness"] = x["witness"]==y["witness"]
                changed += not item["sameWitness"]
            groups[x["kind"]].append(json.dumps(item,sort_keys=True)+"\n")
assert jobs == 6 and before == {"overlap":100,"unknown":9}
digests = {k:hashlib.sha256("".join(sorted(v)).encode()).hexdigest() for k,v in groups.items()}
print(json.dumps(dict(transitions=counts,total=total,maxima=peak,reasons=reasons,
                      blocked=blocked,jobs=jobs,changedWitness=changed,journals=digests),
                 sort_keys=True,indent=2))
