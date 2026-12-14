"""Require repeatability separately from successful geometry."""
from pathlib import Path
import json
import sys


def load(root):
    files = [(root/f"six-{mode}-{rep}.json").read_bytes() for mode in (0,1) for rep in (1,2)]
    if not files[0] or len(set(files))!=1:
        raise ValueError("repeat or mode drift")
    obj = json.loads(files[0])
    if len(obj["cases"])!=6 or sum(len(c["links"]) for c in obj["cases"])!=109:
        raise ValueError("coverage")
    return obj


def compare(old,new):
    if old["counts"]!={"overlap":92,"unknown":17}:
        raise ValueError("control")
    gained = lost = changed = 0
    for a,b in zip(old["cases"],new["cases"],strict=True):
        if a["result"]["plan"]!=b["result"]["plan"]:
            raise ValueError("plan")
        for p,q in zip(a["links"],b["links"],strict=True):
            if p["edge"]!=q["edge"]:
                raise ValueError("edge")
            if p["kind"]=="overlap":
                lost += q["kind"]!="overlap"
                changed += p["witness"]!=q["witness"]
            gained += p["kind"]=="unknown" and q["kind"]=="overlap"
    return dict(control=old["counts"],candidate=new["counts"],gained=gained,lost=lost,
                changedWitness=changed,exports=sum("sha256" in c["result"] for c in new["cases"]),
                passed=sum(c["result"]["status"]=="pass" for c in new["cases"]))


if __name__=="__main__":
    root=Path(sys.argv[1])
    summary=compare(load(root/"r4"),load(root/"r41"))
    print(json.dumps(summary,sort_keys=True))
    sys.exit(int(bool(summary["lost"] or summary["changedWitness"] or summary["passed"]!=6)))
