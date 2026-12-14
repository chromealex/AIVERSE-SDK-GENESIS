"""Use C23's frozen source bytes in memory. Emit only aggregate measurements."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from types import ModuleType

import morphospace as m
from morphospace.q1 import require

REV = "35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
ROOT = "research/ms10q-r4-c23/"
BASE = "8558f9816f8e20aeef382d0cc75a3305467a0c5e"


def read(path, rev=REV):
    return subprocess.check_output(["git","show",rev+":"+path])


freeze = read(ROOT+"FREEZE.md").decode()


def source(path, rev=REV):
    data = read(path,rev)
    require(f"{path} {'C23' if rev==REV else rev} {hashlib.sha256(data).hexdigest()}" in freeze,
            "freeze mismatch")
    return compile(data,path,"exec")


def load(name, code):
    mod = sys.modules[name] = ModuleType(name)
    mod.__package__ = name.rpartition(".")[0]
    exec(code,mod.__dict__)
    return mod


def setup():
    pins = json.loads(read(ROOT+"pins.json"))
    require(hashlib.sha256(read(ROOT+"pins.json")).hexdigest() in freeze,"pins digest")
    r = sys.modules["morphospace.r4"] = m.r4 = ModuleType("morphospace.r4")
    r.__package__ = r.__name__
    r.__path__ = []
    for name in ("field","contacts","union","refine","tree","extract","attribution","uv",
                 "rig","materials"):
        path = "morphospace/r4/"+name+".py"
        setattr(r,name,load("morphospace.r4."+name,source(path,pins[path][0])))
    exec(source("morphospace/r4/__init__.py"),r.__dict__)
    r.package = r
    sys.modules["owners"] = r
    return r


def archived():
    sys.path.insert(0,"research/ms10q-package")
    pins = json.loads(read(ROOT+"pins.json"))
    for name in ("morphospace_boundary","morphospace_sections_s11"):
        path = next(p for p in pins if p.endswith("/"+name+".py"))
        load(name,source(path,pins[path][0]))
    trial = load("trial",source(ROOT+"trial.py"))
    path = "research/ms10q-r2-c17/references-0.jsonl"
    selected = [row for row in map(json.loads,read(path,BASE).splitlines())
                if row["status"]=="pass"]
    require(len(selected)==2 and len({row["seed"] for row in selected})==2,"archive")
    files = sorted(Path("morphospace/references").glob("*.json"))
    counts = Counter()
    for row in selected:
        seed = row["seed"]
        file = files[row["case"]]
        require(row["limit"]==trial.CAPS[file.stem],"cap")
        v = m.read(file)
        body = m.plan(v,seed)
        result = trial.measure(v,seed,body,None,row["limit"])
        counts[result["stage"],result.get("reason","")] += 1
        for key in ("cap","geometry","materials","detail","smooth","s11","joint"):
            if key in result:
                counts[key,result[key]] += 1
    print("C23 frozen archived probes",dict(counts))


def synthetic():
    from check import inputs, witness, rejected
    from controls import gap, thin
    from path_checks import transition, serialized
    inputs(curvature=True)
    witness()
    transition(rejected)
    rejected("contact gap",m.r4.build,gap())
    out = m.r4.build(thin())
    require(set(out["faceParts"])=={"a0"} and
            m.q1.digest(out)==m.q1.digest(m.r4.build(thin())),"thin repeat")
    # Feed the actual closed one-owner surface to attribution with a missing
    # participant. This component test does not disable C12 on the main path.
    plan = gap()
    plan["parts"][0] = thin()["parts"][0]
    sample = m.r4.union.prepare(m.r4.field.prepare(plan))
    rejected("swallowed source",m.r4.attribution.assign,plan,out,sample)
    print("frozen gap, thin repeat and absent owner verified")
    serialized(rejected)


if __name__=="__main__":
    setup()
    if sys.argv[1:]==["archive"]:
        archived()
    else:
        synthetic()
