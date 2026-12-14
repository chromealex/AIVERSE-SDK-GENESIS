"""Audit archived evidence and fail separately on acceptance."""
from collections import Counter
import gzip
import json
from pathlib import Path
import subprocess
import sys
from morphospace.q1 import require
from audit import summary

ROOT=Path(__file__).parent
C13="5fdcbe9aef46a8a3df26f3265cc3b2321b06207e:research/ms10q-events-blind/cross.json"


def verify():
    require(subprocess.check_output(["git","show",C13])==(ROOT/"cross.json").read_bytes(),
            "independent stratum comparison")
    with gzip.open(ROOT/"audit.jsonl.gz") as f:
        rows=list(map(json.loads,f))
    report=summary(rows)
    require(report==json.loads((ROOT/"audit.json").read_text()),"summary drift")
    cases={(r["seed"],r["pair"]):r for r in rows if r["t14"]==50000000000000}
    require(len(cases)==182,"midpoint coverage")
    counts=Counter()
    for r in map(json.loads,(ROOT/"mid.jsonl").read_text().splitlines()):
        sample=cases.pop((r["seed"],r["pair"]))
        require((r["status"]=="preflight")==bool(sample["error"]),"preflight substitution")
        counts[r["status"]]+=1
    require(not cases,"skipped midpoint")
    print("Midpoints",dict(counts))
    print("E1 thickness failures",sum(r[s]["failed"] for r in report for s in ("original","added")))
    print("Independent stratum comparison complete")


if __name__=="__main__":
    verify()
