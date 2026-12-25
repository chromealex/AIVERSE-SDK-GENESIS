"""Private, read-only owner integration. All temporary files stay in BUILD_ROOT."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

BASE="a6201108d121cd40f0f02ca5c33d873f7c5a8167"
C17="768d623b7149ca1694508ea9d1301830eca9f7c9"
FILES={6:"sections",7:"junctions",9:"join_smooth",12:"contacts",23:"mesh"}
HERE=Path(__file__).parent


def git(*args):
    return subprocess.check_output(["git",*args],stderr=subprocess.DEVNULL)


def require(ok,reason):
    if not ok:
        raise ValueError(reason)


def resolve(rev):
    require(re.fullmatch("[0-9a-f]{8,40}",rev),"commit only")
    sha=git("rev-parse","--verify",rev+"^{commit}").decode().strip()
    require(git("merge-base",sha,BASE).decode().strip()==BASE,"unexpected base")
    return sha


def manifest(specs):
    pins={}
    for spec in specs:
        owner,rev=spec.split("=")
        owner=int(owner)
        name="morphospace/"+FILES[owner]+".py"
        require(name not in pins,"duplicate owner")
        sha=resolve(rev)
        content=git("show",sha+":"+name)
        pins[name]=dict(owner=owner,sha=sha,sha256=hashlib.sha256(content).hexdigest())
    return pins


def composed(path,pins):
    raw=git("show",pins[path]["sha"]+":"+path)
    return raw


def verify(pins):
    require(pins==manifest([str(x["owner"])+"="+x["sha"] for x in pins.values()]),"pins")
    changes=git("diff","--name-only",C17,"--","morphospace","CMakeLists.txt","tests",
                "src","plugin.json","docs/morphospace-q1.md","research/ms10q-package",
                "research/ms10q-events-package","research/morphospace10-integration").decode().splitlines()
    meta="research/morphospace10-integration/feature.json"
    require(Path(meta).read_bytes()==git("show","f6a96cba:"+meta),"registered metadata")
    require(set(changes)<=set(pins)|{meta},"unexpected drift")
    for path,pin in pins.items():
        require(Path(path).read_bytes()==composed(path,pins),"owner drift")


def stage(specs):
    root=Path(tempfile.mkdtemp(prefix="r1-",dir=os.environ["BUILD_ROOT"]))
    data=git("archive",C17,"morphospace","tests","research/ms10q-package")
    subprocess.run(["tar","-xf","-","-C",root],input=data,check=True)
    pins=manifest(specs)
    for path,pin in pins.items():
        (root/path).write_bytes(composed(path,pins))
    (root/"pins.json").write_text(json.dumps(pins,indent=2)+"\n")
    return root


if __name__=="__main__":
    if len(sys.argv)>1:
        print(stage(sys.argv[1:]).name)
    else:
        verify(json.loads((HERE/"pins.json").read_text()))
        print("R1 fixed grid, endpoints, validator, package and owner source checks passed")
