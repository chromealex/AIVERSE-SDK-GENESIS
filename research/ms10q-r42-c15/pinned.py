"""Import verified R4/R4.1 files from Git in memory."""
import hashlib
import json
import subprocess
import sys
from types import ModuleType
import morphospace as m

R4 = "35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
ENTRY = "de882ba9f2a9c6991e022481ab760a46121b5694"
R41 = "25818cdad49175161173401d4ef7d0563a60438e"


def read(rev,path):
    return subprocess.check_output(["git","show",rev+":"+path])


def verified(rev,path,sha):
    data = read(rev,path)
    if hashlib.sha256(data).hexdigest()!=sha:
        raise ValueError("unverified file")
    return data


def load(name,path,data):
    mod = sys.modules[name] = ModuleType(name)
    mod.__package__ = name.rpartition(".")[0]
    mod.__file__ = path
    exec(compile(data,path,"exec"),mod.__dict__)
    return mod


def overlay(rev,root):
    manifest = read(rev,root+"FREEZE.md").decode()
    data = read(rev,root+"pins.json")
    if hashlib.sha256(data).hexdigest() not in manifest:
        raise ValueError("pins digest")
    return {path:verified(owner,path,sha)
            for path,(owner,sha) in json.loads(data).items()}


def control():
    data = {}
    for line in read(R4,"research/ms10q-r4-c23/FREEZE.md").decode().splitlines():
        if line.startswith("- "):
            _,path,rev,sha = line.split()
            data[path] = verified(ENTRY if rev=="C23" else rev,path,sha)
    patches = overlay(R41,"research/ms10q-r41-c23/")
    if len(data)!=17 or len(patches)!=5 or not patches.keys()<=data.keys():
        raise ValueError("control roster")
    return data | patches


def install(data):
    r = sys.modules["morphospace.r4"] = m.r4 = ModuleType("morphospace.r4")
    r.__package__ = r.__name__
    r.__path__ = []
    for name in ("field","contacts","union","refine","tree","extract","attribution","uv",
                 "rig","materials"):
        path = "morphospace/r4/"+name+".py"
        setattr(r,name,load("morphospace.r4."+name,path,data[path]))
    path = "morphospace/r4/__init__.py"
    exec(compile(data[path],path,"exec"),r.__dict__)
    return r
