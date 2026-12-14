"""Direct owner files only. Verify against base and owner revisions before building."""
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

BASE="7a14478c2dc28c1b5c7461be575b57961d991ed2"
HERE=Path(__file__).parent
FILES=("morphospace/junctions.py","morphospace/mesh.py")


def git(*args):
    return subprocess.check_output(["git",*args],stderr=subprocess.DEVNULL)


def require(ok,reason):
    if not ok:
        raise ValueError(reason)


def resolve(rev):
    require(re.fullmatch("[0-9a-f]{8,40}",rev),"use pinned commit")
    sha=git("rev-parse","--verify",rev+"^{commit}").decode().strip()
    require(git("merge-base",sha,BASE).decode().strip()==BASE,"unexpected base")
    return sha


def main():
    if len(sys.argv)==3:
        # Stage a pair in a private external directory. Never change a checkout.
        import os,tempfile,shutil
        root=Path(tempfile.mkdtemp(prefix="probe-",dir=os.environ["BUILD_ROOT"]))
        for p in ("morphospace","tests","research/ms10q-package"):
            shutil.copytree(p,root/p,ignore=shutil.ignore_patterns("__pycache__","*.pyc"))
        pins={}
        for name,rev in zip(FILES,sys.argv[1:]):
            sha=resolve(rev)
            raw=git("show",sha+":"+name)
            (root/name).write_bytes(raw)
            pins[name]=dict(sha=sha,sha256=hashlib.sha256(raw).hexdigest())
        (root/"pins.json").write_text(json.dumps(pins,indent=2)+"\n")
        print(root.name)
        return
    require(len(sys.argv)==1,"usage: pins.py [C7_SHA C23_SHA]")
    pins=json.loads((HERE/"pins.json").read_text())
    require(set(pins)==set(FILES),"owner set")
    for name,pin in pins.items():
        raw=Path(name).read_bytes()
        require(hashlib.sha256(raw).hexdigest()==pin["sha256"],"owner digest")
        require(git("show",resolve(pin["sha"])+":"+name)==raw,"owner source")
    changes=git("diff","--name-only",BASE,"--","src","plugin.json","morphospace","tests",
                "CMakeLists.txt","research/ms10q-package",
                "research/morphospace10-integration").decode().splitlines()
    require(Path("docs/morphospace-q1.md").read_bytes()==git("show","32832b9b:docs/morphospace-q1.md"),"E1 protocol")
    owners=json.loads(Path("research/ms10q-events-package/owners.json").read_text())
    for name,sha in owners.items():
        require(Path(name).read_bytes()==git("show",resolve(sha)+":"+name),"E1 owner drift")
    require(Path("morphospace/transitions.py").read_bytes().startswith(git("show",BASE+":morphospace/transitions.py")),"V1")
    q=git("show",BASE+":morphospace/q1.py").replace(b"    preflight(body)",b"    return export_active(v,seed,body)\n\n\ndef export_active(v,seed,body):\n    preflight(body)")
    require(q==Path("morphospace/q1.py").read_bytes(),"Q1 chain drift")
    require(Path("CMakeLists.txt").read_bytes().startswith(git("show",BASE+":CMakeLists.txt")),"CTest base")
    require(set(changes)<=set(FILES)|set(owners)|{"CMakeLists.txt","morphospace/q1.py","morphospace/event_snapshot.py"},"unapproved drift")
    print("base and two pinned owner modules verified")


if __name__=="__main__":
    main()
