"""Reconstruct the R4.1 overlay from Git objects, outside every checkout."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
BASE = "8558f9816f8e20aeef382d0cc75a3305467a0c5e"
CONTROL = "35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
ENTRY = "de882ba9f2a9c6991e022481ab760a46121b5694"
PATCHES = {12:"contacts",7:"union",18:"attribution",2:"refine",19:"extract"}
ROOT = Path(os.environ["BUILD_ROOT"]).resolve() / "r41"


def git(*args):
    return subprocess.check_output(["git",*args])


def content(rev, path):
    return git("show",rev+":"+path)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def control():
    rows = {}
    manifest = content(CONTROL,"research/ms10q-r4-c23/FREEZE.md")
    for line in manifest.decode().splitlines():
        if line.startswith("- "):
            _, path, rev, sha = line.split()
            rev = ENTRY if rev=="C23" else rev
            assert digest(content(rev,path))==sha
            rows[path] = [rev,sha]
    assert len(rows)==17
    return rows


def collect():
    pins = {}
    for number, name in PATCHES.items():
        ref = f"codex/genesis-ms10q-r41-c{number}"
        path = f"morphospace/r4/{name}.py"
        rev = git("log","-1","--format=%H",ref,"--",path).decode().strip()
        assert rev, path
        pins[path] = [rev,digest(content(rev,path))]
    return pins


def stage(pins):
    rows = control()
    assert ROOT.is_absolute() and not ROOT.is_relative_to(Path.cwd())
    ROOT.mkdir(exist_ok=True)
    assert not list(ROOT.rglob("*.pyc"))
    paths = git("ls-tree","-r","--name-only",BASE,"morphospace","tests").decode().splitlines()
    paths = [p for p in paths if p.endswith((".py",".json"))]
    sources = {p:content(BASE,p) for p in paths}
    sources["gates.py"] = content(BASE,"research/ms10q-package/gates.py")
    sources["control_contacts.py"] = content(rows["morphospace/r4/contacts.py"][0],
                                              "morphospace/r4/contacts.py")
    assert set(pins)=={f"morphospace/r4/{name}.py" for name in PATCHES.values()}
    for path, (rev, sha) in (rows | pins).items():
        data = content(rev,path)
        assert digest(data)==sha, path
        if path.startswith("morphospace/"):
            sources[path] = data
        elif Path(path).name in {"trial.py","controls.py","morphospace_sections_s11.py",
                                 "morphospace_boundary.py"}:
            sources[Path(path).name] = data
    assert {str(p.relative_to(ROOT)) for p in ROOT.rglob("*.py")} <= sources.keys()
    for path, data in sources.items():
        dest = ROOT/path
        assert dest.resolve().is_relative_to(ROOT)
        dest.parent.mkdir(exist_ok=True,parents=True)
        dest.write_bytes(data)
    print("verified R4 files",len(rows),"overlays",len(pins))


if __name__=="__main__":
    if sys.argv[1:]==["--collect"]:
        print(json.dumps(collect(),sort_keys=True,indent=2))
    elif sys.argv[1:]==["--control"]:
        print("verified R4 files",len(control()))
    else:
        stage(json.loads((HERE/"pins.json").read_text()))
