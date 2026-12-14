"""Reconcile anonymous evidence without publishing subject order or labels."""
from collections import Counter
import json
from assemble import ROOT, sha


def read(version):
    data = (ROOT/f"{version}-1.jsonl").read_bytes()
    assert data==(ROOT/f"{version}-2.jsonl").read_bytes()
    rows = list(map(json.loads,data.splitlines()))
    assert len(rows)==6
    return rows,sha(data)


old,old_sha = read("r41")
new,new_sha = read("r42")
evidence = []
stages = Counter()
stops = Counter()
transitions = Counter()
previous = Counter()
for a,b in zip(old,new,strict=True):
    assert a["plan"]==b["plan"]
    stages.update(b["entered"])
    if "refusal" in b:
        stops[b["refusal"]]+=1
    else:
        stops.update(k+" "+str(v) for k,v in b["checks"].items() if v is not True)
    for x,y in zip(a["edges"],b["edges"],strict=True):
        assert x["pair"]==y["pair"]
        previous[x["kind"]]+=1
        transitions[x["kind"]+"_"+y["kind"]]+=1
        row = dict(previous=x["kind"],current=y["kind"],proof=y["proof"])
        if x["kind"]==y["kind"]=="overlap":
            row["sameWitness"] = x["witness"]==y["witness"]
        evidence.append(row)
assert previous=={"overlap":100,"unknown":9}
evidence.sort(key=lambda r:json.dumps(r,sort_keys=True))
summary = dict(reference=old_sha,candidate=new_sha,transitions=transitions,
               entered=stages,refusals=stops,exported=sum("glb" in x for x in new),
               accepted=sum(x.get("accepted",False) for x in new))
for group,rows in (("formerUnknown",[r for r in evidence if r["previous"]=="unknown"]),
                   ("formerOverlap",[r for r in evidence if r["previous"]=="overlap"])):
    (ROOT/(group+".jsonl")).write_text("".join(json.dumps(r,sort_keys=True)+"\n" for r in rows))
print(json.dumps(summary,sort_keys=True))
