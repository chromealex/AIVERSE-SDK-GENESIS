"""Load only pinned tests and modules in RAM. No staged files."""
import hashlib
import runpy
import subprocess
import sys
from types import ModuleType
from pathlib import Path

C15 = "809b5d3b78bc520dce1bbb96b7af2cec50702367"
REV = "25818cdad49175161173401d4ef7d0563a60438e"


def source(rev,path):
    return compile(subprocess.check_output(["git","show",rev+":"+path]),path,"exec")


def load(name):
    mod = sys.modules[name] = ModuleType(name)
    exec(source(C15,"research/ms10q-r4-c15/"+name+".py"), mod.__dict__)
    return mod


if __name__=="__main__":
    f = load("frozen")
    rows = [line.split() for line in f.freeze.splitlines() if line.startswith("- ")]
    if len(rows)!=17:
        raise ValueError("control file count")
    for _,path,rev,digest in rows:
        if rev=="C23":
            rev = "de882ba9f2a9c6991e022481ab760a46121b5694"
        if hashlib.sha256(f.read(path,rev)).hexdigest()!=digest:
            raise ValueError("control digest")
    r = f.setup()
    if sys.argv[1:] in (["frozen"],["archive"]):
        from compare import overlay,compare
        control = r.contacts
        overlay(f,r,REV)
        if sys.argv[1:]==["archive"]:
            compare(f,r,control)
            sys.exit(0)
    elif sys.argv[1:]!=["control"]:
        raise ValueError("configuration")
    tests = runpy.run_path(str(Path(__file__).with_name("check.py")))
    tests["run"](r)
    if sys.argv[1]!="control":
        tests["candidate"](r)
        tests["interlayer"](r)
    for name in ("controls","check","path_checks"):
        load(name)
    f.synthetic()
