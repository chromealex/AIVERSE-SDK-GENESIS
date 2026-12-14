"""Reconstruct the frozen three-file overlay and check producer evidence."""
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from audit import ROOT,C14,archive,compare,digest,read,module,old,need

FREEZE="a671a602201e57dca8bfc03adfbf071d0acd683f"
SOURCE="research/ms10q-r42-c23/"
HERE=Path(__file__).parent.resolve()


def stage(root):
    os.environ["BUILD_ROOT"]=str(root)
    manifest=read(FREEZE,SOURCE+"FREEZE.md").decode()
    local=root/"driver"
    local.mkdir()
    for name in ("assemble.py","measure.py","pins.json"):
        data=read(FREEZE,SOURCE+name)
        need(SOURCE+name+" "+hashlib.sha256(data).hexdigest() in manifest,"driver lock")
        (local/name).write_bytes(data)
    assembler=module(FREEZE,SOURCE+"assemble.py")
    assembler.HERE=local
    saved=os.dup(1)
    try:
        os.dup2(2,1)
        assembler.stage()
    finally:
        os.dup2(saved,1)
        os.close(saved)
    for version in ("r41","r42"):
        for name in ("audit.jsonl.gz","mid.jsonl"):
            path="research/ms10q-r2-c17/"+name
            dest=root/version/path
            dest.parent.mkdir(parents=True,exist_ok=True)
            dest.write_bytes(read("8558f9816f8e20aeef382d0cc75a3305467a0c5e",path))
    for path,(rev,s) in json.loads((local/"pins.json").read_bytes()).items():
        need(path+" "+rev+" "+s in manifest,"overlay lock")
        need(hashlib.sha256((root/"r42"/path).read_bytes()).hexdigest()==s,"overlay")


def run(root,version):
    outputs=[]
    for seed in ("1","2"):
        folder=root/version
        paths=[folder,folder/"tests",root/"driver",ROOT/"research/ms10q-r41-c23"]
        env=dict(os.environ,PYTHONHASHSEED=seed,PYTHONPATH=os.pathsep.join(map(str,paths)))
        data=subprocess.check_output([sys.executable,"-B",HERE/"worker.py",version],
                                     cwd=folder,env=env)
        outputs.append(data)
        print(version,seed,"complete",file=sys.stderr,flush=True)
    need(outputs[0]==outputs[1],"repeat mismatch")
    return json.loads(outputs[0])


def main():
    os.chdir(ROOT)
    base=Path(os.environ["BUILD_ROOT"]).resolve()
    need(not sys.flags.optimize and base.is_dir() and not base.is_relative_to(ROOT),"external")
    a,b=archive()
    from contextlib import redirect_stdout
    import io
    with tempfile.TemporaryDirectory(dir=base,prefix="paired-") as name:
        root=Path(name)
        with redirect_stdout(io.StringIO()):
            stage(root)
        control=run(root,"r41")
        c=run(root,"r42")
    need(digest(old.index(control))==digest(old.index(b)),"R4.1 repeat")
    saved=json.loads(read(C14,"research/ms10q-r41-c14/results.json"))
    for panel in (control,c):
        conditions={r["result"]["plan"]:r["conditions"] for r in panel["cases"]}
        need(digest(conditions)==saved["conditions"],"input drift")
    report=compare(a,b,c)
    report["conditions"]=saved["conditions"]
    report["C23"]=[panel["journal"] for panel in (control,c)]
    report["proofs"]=Counter(e["proof"]["reason"] for row in c["cases"] for e in row["links"])
    report["refusals"]=Counter(row["refusal"] for row in c["cases"] if "refusal" in row)
    from peer import owner
    owner(report,b,c)
    print(json.dumps(report,indent=2,sort_keys=True))


if __name__=="__main__":
    main()
