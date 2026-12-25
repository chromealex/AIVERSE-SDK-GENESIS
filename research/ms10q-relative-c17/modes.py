"""E2 paired native export audit, no rendering or implicit cap."""
import json
from collections import Counter
import sys
from pathlib import Path
base=Path(__file__).parent.parent/"ms10q-repair-c17/mid.jsonl"
def load(path):
    with open(path) as f:
        return list(map(json.loads,f))
e1=load(base)
rows=load(sys.argv[1])
modes=[{(r["seed"],r["pair"]):{k:v for k,v in r.items() if k!="mode"}
        for r in rows if r["mode"]==m} for m in (0,1)]
keys={(s,i) for i in range(91) for s in (42,43)}
if (len(rows)!=364 or any(set(m)!=keys for m in modes) or modes[0]!=modes[1]
        or len(e1)!=182 or {(r["seed"],r["pair"]) for r in e1}!=keys):
    raise ValueError("coverage or mode mismatch")
changes=Counter()
tests=Counter()
for old in e1:
    row=modes[0][old["seed"],old["pair"]]
    changes[old["status"]+" to "+row["status"]]+=1
    if row["status"]=="exported":
        if len(row["sha256"])!=64 or set(row["checks"])!={"geometry","smooth","detail","materials"}:
            raise ValueError("missing checks")
        tests.update(k for k,v in row["checks"].items() if v=="pass")
    elif row["status"]!="rejected" or not row["reason"]:
        raise ValueError("unexpected preflight failure or empty report")
print(json.dumps(dict(sameModes=True,paired=changes,passed=tests),sort_keys=True))
