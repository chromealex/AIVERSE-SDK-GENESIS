"""Reproduce the exact frozen C23 stage outside the checkout."""
from compare import ROOT, show, need, BASE
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

LOCK="35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
AREA="research/ms10q-r4-c23/"
C4="62a1924ea3e87529f27076cfd4a1d4bf0fdad4ba"


def stage():
    build=Path(os.environ["BUILD_ROOT"]).resolve()
    need(build.is_dir() and not build.is_relative_to(ROOT),"external BUILD_ROOT required")
    root=Path(tempfile.mkdtemp(dir=build,prefix="paired-"))
    output=Path(tempfile.mkdtemp(dir=build,prefix="output-"))
    doc=show(AREA+"FREEZE.md",LOCK).decode()
    need(BASE in doc and not sys.flags.optimize,"freeze or runtime")
    for path in ["morphospace/r4/__init__.py",AREA+"stage.py",AREA+"pins.json",AREA+"trial.py"]:
        raw=show(path,LOCK)
        need(path+" C23 "+hashlib.sha256(raw).hexdigest() in doc,"owner hash")
        (root/path).parent.mkdir(parents=True,exist_ok=True)
        (root/path).write_bytes(raw)
    (root/AREA/"adapter.py").write_bytes(show("research/ms10q-r4-c4/adapter.py",C4))
    gitdir=subprocess.check_output(["git","rev-parse","--absolute-git-dir"],cwd=ROOT,text=True).strip()
    env=dict(os.environ,GIT_DIR=gitdir,BUILD_ROOT=str(output))
    subprocess.run([sys.executable,"-B",AREA+"stage.py"],cwd=root,env=env,check=True)
    package=output/"r4"
    for path in ("audit.jsonl.gz","mid.jsonl"):
        relative="research/ms10q-r2-c17/"+path
        (package/relative).parent.mkdir(parents=True,exist_ok=True)
        (package/relative).write_bytes(show(relative))
    env=dict(os.environ,PYTHONPATH=os.pathsep.join(str(p) for p in
          (package,package/"tests",package/"research/ms10q-package",root/AREA)))
    results=[]
    for seed in ("0","1"):
        data=subprocess.check_output([sys.executable,"-B",str(Path(__file__).with_name("probe.py").resolve())],
                                     env=dict(env,PYTHONHASHSEED=seed),cwd=package)
        results.append(data)
        print("completed offline process",len(results),file=sys.stderr,flush=True)
    need(results[0]==results[1],"independent replay drift")
    sys.stdout.buffer.write(results[0])


if __name__=="__main__":
    stage()
