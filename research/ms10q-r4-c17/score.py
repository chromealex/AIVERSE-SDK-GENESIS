"""Audit identities, mode parity, independent repeat and strict release status."""
from collections import Counter
import json
from pathlib import Path
import sys
from morphospace.q1 import require
from matrix import jobs,bind


def evaluate(folder,scope,mode):
    bind()
    raw = (folder/(scope+".jsonl")).read_bytes()
    require(raw==(folder/(scope+"-repeat.jsonl")).read_bytes(),"repeat mismatch")
    rows = list(map(json.loads,raw.splitlines()))
    for r,job in zip(rows,jobs(scope),strict=True):
        require(tuple(r[k] for k in ("scope","index","seed","mode","tick"))==job[:-1],"roster")
        require(job[-1] is None or r["plan"]==job[-1],"plan")
        if "sha256" in r:
            require(r["stats"]["stage"]=="exported" and len(r["sha256"])==64,"export")
            require(set(r["checks"])=={"legacy","s11","geometry","boundary","smooth","materials","joint"},"gates")
            require((r["status"]=="pass")== (set(r["checks"].values())=={"pass"}),"decision")
        else:
            require(r["status"]=="rejected" and r["reason"],"unexplained")
    for a,b in zip(rows[::2],rows[1::2],strict=True):
        require(dict(a,mode=1)==b,"numeric drift")
    group=rows[mode::2]
    return dict(count=len(group),passed=sum(r["status"]=="pass" for r in group),
                exported=sum("sha256" in r for r in group),
                stages=Counter(r["stats"]["stage"] for r in group),
                reasons=Counter(r["reason"] for r in group if "reason" in r))


if __name__=="__main__":
    report={s:evaluate(Path(sys.argv[1]),s,int(sys.argv[2])) for s in ("reference","midpoint")}
    print(json.dumps(report,sort_keys=True))
    sys.exit(int(any(r["passed"]!=r["count"] for r in report.values())))
