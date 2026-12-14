"""Read-only adapter for C17 producer logs, including interrupted matrices."""
from collections import Counter
import json
import re
import sys
from compare import need, show, rows, baseline, evaluate, ingest_c17, plans
from schedule import assigned
from stage import LOCK, AREA

PRODUCER="f95931b2de879e71b462c0718fb3d484288db756"
DIRECTORY="research/ms10q-r4-c17/"


def verify_lock(rev):
    lock=json.loads(show(DIRECTORY+"lock.json",rev))
    expected={}
    for line in show(AREA+"FREEZE.md",LOCK).decode().splitlines():
        if line.startswith("- morphospace/r4/"):
            _,path,_,h=line.split()
            expected[path.split("/")[-1]]=h
    need(len(expected)==11 and lock==dict(sources=expected,freeze=LOCK),"source drift")
    need(show(DIRECTORY+"matrix.py",rev)==show(DIRECTORY+"matrix.py",PRODUCER),
         "reader review required")


def aggregate(rev):
    need(re.fullmatch("[0-9a-f]{40}",rev),"full SHA")
    verify_lock(rev)
    old=baseline()
    slots=assigned(old,plans())
    for k,b in old.items():
        b["slots"]=len(slots[k[1:]])
    journal=[]
    replay={}
    counts={}
    for scope in ("reference","midpoint"):
        def optional(name):
            import subprocess
            try:
                return show(DIRECTORY+name+".jsonl",rev)
            except subprocess.CalledProcessError:
                return None
        src=optional(scope)
        repeat=optional(scope+"-repeat")
        need(src is not None or repeat is None,"orphan replay")
        replay[scope]=None if repeat is None else src==repeat
        batch=rows(src) if src is not None else []
        need(all(r["scope"]==scope for r in batch),"scope")
        journal.extend(batch)
    records=ingest_c17(journal,old)
    for r in records:
        name=r["scope"]+"-"+str(r["mode"])
        totals=counts.setdefault(name,Counter())
        totals["reported"]+=1
        totals["exported"]+=r["status"]=="exported"
        totals["passed"]+=r.get("checks",{}).get("joint")=="pass" and all(
            x=="pass" for x in r.get("checks",{}).values())
    result=evaluate(old,records)
    result["producer_totals_before_pairing"]=counts
    result["repeat"]=replay
    result["complete"] &= all(replay.values())
    result["producer"]=rev
    return result


if __name__=="__main__":
    report=aggregate(sys.argv[1])
    print(json.dumps(report,indent=2,sort_keys=True))
    sys.exit(int(not report["complete"]))
