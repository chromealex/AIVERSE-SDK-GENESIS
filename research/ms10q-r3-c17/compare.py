"""Reconcile unchanged R2 controls against the paired, independently staged candidate."""
import json
from pathlib import Path
from collections import Counter

here = Path(__file__).resolve().parent


def read(folder,scope,mode):
    raw = (folder/f"{scope}-{mode}.jsonl").read_text()
    rows = list(map(json.loads,raw.splitlines()))
    keyed = {(r["index"],r["seed"]):r for r in rows}
    expected = {(i,s) for i in range(14 if scope=="reference" else 91) for s in (42,43)}
    if set(keyed)!=expected or len(rows)!=len(expected):
        raise ValueError("coverage")
    return keyed


def report(rows):
    emitted = [r for r in rows.values() if "sha256" in r]
    counts = {gate:sum(r[gate]=="pass" for r in emitted)
              for gate in ("legacy","s1","s11","boundary","geometry","materials","smooth")}
    counts.update(exported=len(emitted),slots=sum(r["slots"] for r in emitted),
                  changedReader=sum(r["s1"]!=r["s11"] for r in emitted),
                  completeRecordedGates=sum(all(r[k]=="pass" for k in
                    ("boundary","s11","geometry","materials","smooth"))
                    and r.get("combined","pass")=="pass" for r in emitted),
                  upstream=Counter(r["reason"] for r in rows.values() if "sha256" not in r))
    return counts


def summarize(scope):
    a,b = [read(here/version,scope,0) for version in ("r2","r3")]
    for version,rows in zip(("r2","r3"),(a,b)):
        if rows != read(here/version,scope,1):
            raise ValueError("mode drift")
    prior = read(here.parent/"ms10q-sections-c17",scope,0)
    if {k:{n:v for n,v in r.items() if n!="s11"} for k,r in a.items()} != prior:
        raise ValueError("R2 binding")
    common = [k for k in a if "sha256" in a[k] and "sha256" in b[k]]
    if any(a[k]["plan"]!=b[k]["plan"] for k in common):
        raise ValueError("plan drift")
    return dict(control=report(a),candidate=report(b),common=len(common),
                lost=sum("sha256" in a[k] and "sha256" not in b[k] for k in a),
                gained=sum("sha256" in b[k] and "sha256" not in a[k] for k in b),
                changedGLB=sum(a[k]["sha256"]!=b[k]["sha256"] for k in common))


if __name__=="__main__":
    print(json.dumps({s:summarize(s) for s in ("reference","midpoint")},indent=2,sort_keys=True))
