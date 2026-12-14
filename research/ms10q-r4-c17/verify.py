"""Offline completeness checks on anonymized C17 evidence, without generating assets."""
from collections import Counter
import gzip
import json
from pathlib import Path


def need(ok):
    if not ok:
        raise ValueError("archive binding")


def validate(folder):
    with gzip.open(folder.parent/"ms10q-r2-c17/audit.jsonl.gz") as f:
        grid = list(map(json.loads,f))
    need(len(grid)==12046 and not any(r["error"] for r in grid))
    midpoint = max(r["t14"] for r in grid)//2
    for scope in ("reference","midpoint","events"):
        rows=list(map(json.loads,(folder/(scope+".jsonl")).read_text().splitlines()))
        if scope=="reference":
            expected={(i,s,None):None for i in range(14) for s in (42,43)}
        else:
            expected={(r["pair"],r["seed"],r["t14"]):r["sha256"] for r in grid
                      if (r["t14"]==midpoint if scope=="midpoint" else "deltaD" in r)}
        need(len(expected)=={"reference":28,"midpoint":182,"events":878}[scope])
        need(len(rows)==2*len(expected))
        for a,b in zip(rows[::2],rows[1::2],strict=True):
            need(a["mode"]==0 and dict(a,mode=1)==b and a["scope"]==scope)
            key=(a["index"],a["seed"],a["tick"])
            need(key in expected and expected.pop(key) in (None,a["plan"]))
            need(a["stats"]["planSha256"]==a["plan"])
            need(a["status"]=="rejected" and a["reason"] and "sha256" not in a)
        need(not expected)
        print(scope,dict(Counter(r["reason"] for r in rows[::2])))


if __name__=="__main__":
    validate(Path(__file__).resolve().parent)
