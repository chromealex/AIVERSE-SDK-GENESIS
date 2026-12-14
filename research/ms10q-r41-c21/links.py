"""Independently replay frozen R4.1 parent links, retaining only aggregates."""
from collections import Counter
import json
import os
from pathlib import Path
import pickle
import subprocess
import sys
import tempfile

from replay import AREA, ROOT, PINS, STAGE, encode, git, matrix, need, stage, verify

FREEZE = "25818cdad49175161173401d4ef7d0563a60438e"


def links(folder, arch, mode):
    import platform
    import morphospace as m
    from morphospace.r4 import field, union, contacts
    import control_contacts
    if arch == "archive":
        from trial import cases
        need(sys.version_info[:3]==(3,10,22) and __debug__, "archive interpreter")
        jobs = list(cases())
        need(len(jobs)==6,"cohort")
        (folder/"jobs").write_bytes(pickle.dumps(jobs))
        return
    need(sys.version_info[:3]==(3,12,0) and platform.machine()==arch,"interpreter")
    jobs = pickle.loads((folder.parent/"jobs").read_bytes())
    totals = Counter()
    rows = []
    for vector,seed,body,slots,cap in jobs:
        snap = m.snapshot(vector,seed,mode)
        original = encode(body)
        prim = field.prepare(body)
        before = control_contacts.prepare(prim,field.distance)
        after = contacts.prepare(prim,field.distance)
        pairs = [(p["parent"],p["id"]) for p in body["parts"] if p["parent"] is not None]
        forward = union.diagnose(body,prim)
        reflected = [after(pair[::-1]) for pair in reversed(pairs)]
        for pair,row,back in zip(pairs,forward,reversed(reflected),strict=True):
            need(tuple(row["owners"])==pair,"parent order")
            old = before(pair)
            for record,order in ((old,pair),(row,pair),(back,pair[::-1])):
                verify(prim,order,record,field.distance)
            if old["kind"] == "overlap":
                need(all(encode(row[k])==encode(old[k]) for k in old),"lost witness")
            totals[old["kind"]+"_"+row["kind"]] += 1
            totals["changed_kind"] += row["kind"]!=back["kind"]
            totals["changed_point"] += row["point"]!=back["point"]
        repeat = [after(pair) for pair in reversed(pairs)]
        for row,other in zip(forward,reversed(repeat),strict=True):
            need(all(encode(row[k])==encode(other[k]) for k in other),"edge traversal")
        need(encode(body)==original,"plan mutation")
        rows.append((snap,body,forward,reflected))
    need(totals["overlap_overlap"]==92 and
         sum(v for k,v in totals.items() if k.startswith("unknown_"))==17,"control")
    (folder/"rows").write_bytes(encode(rows))
    (folder/"totals").write_bytes(encode(totals))
    print(arch,mode,dict(totals),flush=True)


def run(root):
    for name,rev in (("stage.py",STAGE),("pins.json",PINS)):
        need(git(FREEZE,AREA+name)==git(rev,AREA+name),"frozen sources")
    for name in ("audit.jsonl.gz","mid.jsonl"):
        path = "research/ms10q-r2-c17/"+name
        need(git(FREEZE,path)==(ROOT/path).read_bytes(),"schedule")
    src = stage(root)
    env = dict(os.environ,PYTHONPATH=os.pathsep.join(map(str,(src,src/"tests"))))
    subprocess.run(["python3","-B",__file__,str(root),"archive","0"],cwd=ROOT,
                   env=env,check=True)
    matrix(root,src,__file__)


if __name__=="__main__":
    try:
        if len(sys.argv)==4:
            links(Path(sys.argv[1]),sys.argv[2],int(sys.argv[3]))
        else:
            base = Path(os.environ["BUILD_ROOT"]).resolve()
            need(ROOT not in (base,*base.parents),"external build")
            with tempfile.TemporaryDirectory(dir=base) as tmp:
                run(Path(tmp))
    except Exception as exc:
        import traceback
        print(type(exc).__name__,[(t.name,t.lineno) for t in traceback.extract_tb(exc.__traceback__)],
              str(exc) if type(exc) is RuntimeError else "stopped")
        sys.exit(1)
