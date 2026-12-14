"""Load only pinned tests and modules in RAM. No staged files."""
import runpy
import subprocess
import sys
from types import ModuleType
from pathlib import Path

C15 = "809b5d3b78bc520dce1bbb96b7af2cec50702367"
EARLY = {"union":"faf202f1617e9cdbff60a20873ebebb574fce68f"}


def source(rev,path):
    return compile(subprocess.check_output(["git","show",rev+":"+path]),path,"exec")


def load(name):
    mod = sys.modules[name] = ModuleType(name)
    exec(source(C15,"research/ms10q-r4-c15/"+name+".py"), mod.__dict__)
    return mod


if __name__=="__main__":
    f = load("frozen")
    r = f.setup()
    if sys.argv[1:]==["early"]:
        for name,rev in EARLY.items():
            code = source(rev,"morphospace/r4/"+name+".py")
            setattr(r,name,f.load("morphospace.r4."+name,code))
    elif sys.argv[1:]!=["control"]:
        raise ValueError("configuration")
    runpy.run_path(str(Path(__file__).with_name("check.py")))["run"](r)
    for name in ("controls","check","path_checks"):
        load(name)
    f.synthetic()
