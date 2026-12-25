"""Rebind the frozen C23 six probes to both packaged ECS modes."""
from collections import Counter
import json
from itertools import combinations
from pathlib import Path
import sys
import morphospace as m
from morphospace import relative_snapshot, events
from morphospace.q1 import digest, require
from matrix import bind,check
from trial import cases


def jobs(mode):
    refs = sorted((Path(m.__file__).parent/"references").glob("*.json"))
    vectors = list(map(m.read,refs))
    pairs = list(combinations(vectors,2))
    rows = list(map(json.loads,Path("research/ms10q-r2-c17/mid.jsonl").read_text().splitlines()))
    for pos,(v,seed,body,slots,_) in enumerate(cases()):
        if slots is None:
            i = pos%3
            vector = m.snapshot(vectors[i],seed,mode)["vector"]
            plan = m.plan(vector,seed)
            require((vector,plan)==(v,body),"reference binding")
            yield ("reference",i,seed,mode,None,digest(body)),plan
        else:
            i = min(r["pair"] for r in rows if r["seed"]==seed and r["mode"]==mode and "sha256" in r)
            a,b = pairs[i]
            tick = events.TICKS//2
            row = next(relative_snapshot.samples(a,b,[tick],seed,mode))
            rev = next(relative_snapshot.samples(b,a,[tick],seed,mode))
            require(row==rev and (row["vector"],row["plan"],row["slots"])==(v,body,slots),"midpoint binding")
            yield ("midpoint",i,seed,mode,tick,digest(body)),row["plan"]


def edges(plan):
    from morphospace.r4 import field,contacts
    ps = field.prepare(plan)
    classify = contacts.prepare(ps,field.distance)
    out = []
    for p in plan["parts"]:
        if p["parent"] is None:
            continue
        owners = (p["parent"],p["id"])
        r = classify(owners)
        kind = r["kind"]
        require(kind in ("overlap","gap","unknown"),"classification")
        if kind=="overlap":
            ids = r["indices"]
            require(tuple(ps[i]["owner"] for i in ids)==owners,"owner drift")
            values = tuple(field.distance(ps[i],r["point"]) for i in ids)
            require(max(values)<0 and values==tuple(r["values"]),"invalid witness")
        out.append(dict(edge=digest(owners),kind=kind,witness=digest([r[k] for k in ("indices","point","values")])))
    return out


if __name__=="__main__":
    bind()
    mode = int(sys.argv[1])
    out = []
    for job,plan in jobs(mode):
        ledger = edges(plan)
        require(digest(plan)==job[-1],"mutation")
        row = check(job)
        del row["mode"]
        out.append(dict(result=row,links=ledger))
    counts = Counter(e["kind"] for case in out for e in case["links"])
    require(len(out)==6 and sum(counts.values())==109,"incomplete ledger")
    print(json.dumps(dict(counts=counts,cases=out),sort_keys=True,allow_nan=False))
