"""Audit only immutable numeric records. Missing measurements never qualify."""
from collections import Counter
import gzip
import json
import hashlib
from pathlib import Path
import sys
import csv
from itertools import combinations
import morphospace as m
from morphospace import transitions
from morphospace.q1 import require

HERE=Path(__file__).parent


def read(path):
    if path.suffix==".gz":
        return gzip.open(path,"rt")
    return path.open()


def classify(row):
    if row["status"]!="rejected":
        return row["status"]
    msg=row["reason"]
    for token in ("thickness","branch has no exposed ring","branch footprint exceeds host",
                  "no monotone exterior annulus","back-facing corner normal","attachment",
                  "overlapping junctions","boundary","invalid or duplicate","nonmanifold",
                  "join ","unrepresentable","section correspondence","face "):
        if token in msg:
            return token.strip()
    return msg.split()[0]


def review(path):
    refs=[m.read(p) for p in sorted(Path("morphospace/references").glob("*.json"))]
    grid=[(i,t) for i,(a,b) in enumerate(combinations(refs,2)) for t in transitions.samples(a,b)]
    with read(path) as f:
        rows=[json.loads(line) for line in f]
    require([(r["pair"],r["t"]) for r in rows]==grid and len(grid)==5455,"incomplete schedule")
    with read(HERE/"plans.csv.gz") as f:
        limits={(int(r["case"][4:]),float(r["t"])):r["admission"] for r in csv.DictReader(f)
                if r["case"].startswith("pair") and r["admission"]!="pass"}
    require(limits=={(r["pair"],r["t"]):r["reason"] for r in rows if classify(r)=="thickness"},
            "admission drift")
    return dict(cases=len(rows),groups=Counter(classify(r) for r in rows),
                seeds=Counter(r["seed"] for r in rows),
                exported=sum("sha256" in r for r in rows),
                qualified=sum(r["status"]=="pass" for r in rows),
                pairsWithFailures=len({r["pair"] for r in rows if r["status"]!="pass"}))


def sources():
    for name,pin in json.loads((HERE/"owners.json").read_bytes()).items():
        require(hashlib.sha256(Path(name).read_bytes()).hexdigest()==pin["sha256"],"owner drift")


if __name__=="__main__":
    sources()
    for path in sys.argv[1:]:
        print(json.dumps(review(Path(path)),sort_keys=True))
