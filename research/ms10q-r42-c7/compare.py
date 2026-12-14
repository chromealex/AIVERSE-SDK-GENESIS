"""Cross-process component replay. Keep the per-edge journal in memory only."""
from collections import Counter
from hashlib import sha256
import json
import os
from pathlib import Path
import subprocess
import sys


def worker(mode):
    from trial import cases
    from morphospace import q1, r4
    from morphospace.r4 import field, union
    root = Path(os.environ["BUILD_ROOT"]).resolve()/mode
    assert Path(union.__file__).resolve()==root/"morphospace/r4/union.py"
    assert Path(field.__file__).resolve()==root/"morphospace/r4/field.py"
    jobs = list(cases())
    assert len(jobs)==6
    logs = []
    for _,_,plan,slots,_ in jobs:
        before = q1.digest(plan)
        r4._start(plan,slots,{})
        prim = field.prepare(plan)
        r4.config(prim)
        records = []
        stop = "checked"
        try:
            sample = union.checked(plan,prim,report=records)
        except ValueError as exc:
            stop = str(exc)
            assert stop in ("contact gap","contact unknown","contact tangent","contact invalid")
        else:
            assert sample.contacts==tuple(records)
        pairs = [(p["parent"],p["id"]) for p in plan["parts"] if p["parent"] is not None]
        assert [tuple(r["owners"]) for r in records]==pairs
        kinds = [r["kind"] for r in records]
        if stop=="checked":
            assert all(k=="overlap" for k in kinds)
        else:
            assert stop=="contact "+next(k for k in kinds if k!="overlap")
        assert before==q1.digest(plan)
        # Compare full transcripts in memory, never print identifiers.
        logs.append([before,stop,records])
    return logs


def read(mode, seed):
    root = Path(os.environ["BUILD_ROOT"]).resolve()/mode
    env = dict(os.environ,PYTHONPATH=os.pathsep.join(map(str,(root,root/"tests"))),
               PYTHONHASHSEED=str(seed))
    rx, tx = os.pipe()
    with os.fdopen(rx,"rb") as stream:
        with subprocess.Popen([sys.executable,"-B",__file__,mode,str(tx)],
                              pass_fds=(tx,),env=env) as proc:
            os.close(tx)
            data = stream.read()
            if proc.wait():
                raise RuntimeError("component replay failed")
    return json.loads(data)


def compare(old,new):
    transitions, reasons, stops = Counter(), Counter(), Counter()
    retained = later = 0
    for (prev,_,a),(now,stop,b) in zip(old,new,strict=True):
        assert prev==now
        stops[stop]+=1
        refused = False
        for x,y in zip(a,b,strict=True):
            assert x["owners"]==y["owners"]
            transitions[x["kind"]+" -> "+y["kind"]]+=1
            if x["kind"]=="overlap" and all(x[k]==y[k] for k in ("point","indices","values")):
                retained+=1
            if refused:
                later+=1
            refused |= y["kind"]!="overlap"
            reasons[(y.get("proof") or {}).get("reason","invalid")]+=1
    assert sum(transitions.values())==109
    assert sum(n for k,n in transitions.items() if k.startswith("overlap "))==100
    assert sum(n for k,n in transitions.items() if k.startswith("unknown "))==9
    return dict(transitions=transitions,reasons=reasons,stops=stops,
                unchanged_witnesses=retained,after_first_refusal=later)


def main():
    old,new = read("r41",1),read("r42",1)
    result = compare(old,new)
    print(json.dumps(result,sort_keys=True),flush=True)
    for mode,logs in (("r41",old),("r42",new)):
        assert logs==read(mode,2)
    print("both complete journals reproduced")
    assert result["reasons"].get("invalid",0)==0


if __name__=="__main__":
    assert __debug__
    folder = "research/ms10q-r42-c23/"
    def source(name):
        return subprocess.check_output(["git","show",os.environ["C23_FREEZE"]+":"+folder+name])
    source("FREEZE.md")
    for path,(_,digest) in json.loads(source("pins.json")).items():
        assert sha256((Path(os.environ["BUILD_ROOT"])/"r42"/path).read_bytes()).hexdigest()==digest
    if len(sys.argv)==1:
        main()
    else:
        assert sys.argv[1] in ("r41","r42") and int(sys.argv[2])>2
        with os.fdopen(int(sys.argv[2]),"w") as stream:
            json.dump(worker(sys.argv[1]),stream,allow_nan=False)
