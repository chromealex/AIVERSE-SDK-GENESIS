"""Reconstruct the owner overlays at fixed commits. Keep link rows private."""
from collections import Counter
import json
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import types
from compare import need,digest,index,registered

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
FROZEN="25818cdad49175161173401d4ef7d0563a60438e"
C17="bda7859106a0f020097fa3c33a6b0bb14e8e5abf"
PATH="research/ms10q-r41-c23/"
BASE="8558f9816f8e20aeef382d0cc75a3305467a0c5e"


def read(path,sha=FROZEN):
    return subprocess.check_output(["git","show",sha+":"+path],cwd=ROOT,stderr=subprocess.DEVNULL)


def setup(build,updated):
    os.environ["BUILD_ROOT"]=str(build)
    owner=types.ModuleType("staging")
    owner.__file__=str(HERE/"run.py")
    lock=read(PATH+"FREEZE.md").decode()
    source=read(PATH+"stage.py")
    pins=read(PATH+"pins.json")
    for p,data in (("stage.py",source),("pins.json",pins)):
        need(PATH+p+" "+hashlib.sha256(data).hexdigest() in lock,"driver binding")
    exec(compile(source,"stage.py","exec"),owner.__dict__)
    old=owner.control()
    selected=json.loads(pins)
    for name,(rev,sha) in selected.items():
        need(name+" "+rev+" "+sha in lock,"replacement lock")
    if not updated:
        selected={k:old[k] for k in selected}
    owner.stage(selected)
    for name in ("audit.jsonl.gz","mid.jsonl"):
        rel="research/ms10q-r2-c17/"+name
        (owner.ROOT/rel).parent.mkdir(exist_ok=True,parents=True)
        (owner.ROOT/rel).write_bytes(read(rel,BASE))
    return owner.ROOT


def run(build,updated):
    folder=setup(build,updated)
    result=[]
    for seed in ("1","2"):
        env=dict(os.environ,PYTHONHASHSEED=seed,PYTHONPATH=os.pathsep.join(map(str,[folder,folder/"tests"])))
        data=subprocess.check_output([sys.executable,"-B",str(HERE/"worker.py")],
                                     env=env,cwd=folder)
        result.append(data)
        print("replay",int(updated),seed,"complete",file=sys.stderr,flush=True)
    need(result[0]==result[1],"replay mismatch")
    return json.loads(result[0])


def main():
    os.chdir(ROOT)
    base=Path(os.environ["BUILD_ROOT"]).resolve()
    need(not sys.flags.optimize and base.is_dir() and not base.is_relative_to(ROOT),"external")
    from contextlib import redirect_stdout
    import io
    panels=[]
    for candidate in (False,True):
        with tempfile.TemporaryDirectory(dir=base,prefix="edge-") as build:
            with redirect_stdout(io.StringIO()):
                panels.append(run(Path(build),candidate))
    before,after=panels
    bindings=[{c["result"]["plan"]:c["conditions"] for c in p["cases"]} for p in panels]
    need(bindings[0]==bindings[1],"input or primitive drift")
    original=json.loads(read("research/ms10q-r41-c17/control.json",C17))
    need(digest(index(original))==digest(index(before)),"C17 control mismatch")
    report=registered(before,after)
    report["conditions"]=digest(bindings[0])
    report["control_binding"]=digest(index(before))
    report["candidate_binding"]=digest(index(after))
    report["refusals"]={}
    for label,p in zip(("control","candidate"),panels):
        counts=Counter()
        for case in p["cases"]:
            r=case["result"]
            if r["status"]=="rejected":
                reason=r["reason"]
                if reason not in ("contact unknown","contact gap","sample budget",
                                  "R4 max_nodes exceeded","R4 max_leaves exceeded",
                                  "ambiguous mixed leaf","leaf budget","node budget",
                                  "R4 attribution: branching boundary","R4 depth exhausted"):
                    reason="other-"+digest(reason)[:12]
                counts[reason]+=1
        report["refusals"][label]=counts
    print(json.dumps(report,indent=2,sort_keys=True))


if __name__=="__main__":
    main()
