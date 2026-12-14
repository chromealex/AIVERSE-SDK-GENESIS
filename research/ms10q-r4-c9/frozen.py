"""Read the C23 frozen case iterator and check only the pre-extraction path in memory."""
from collections import Counter
import hashlib
import json
import subprocess
import sys
import types
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT),str(ROOT/"research/ms10q-package")]
import gates
import morphospace.r4 as r4
from morphospace import q1

PIN = "35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
PATH = "research/ms10q-r4-c23/"


def blob(path,rev=PIN):
    return subprocess.check_output(["git","show",rev+":"+path],cwd=ROOT,stderr=subprocess.PIPE)


def load():
    freeze = blob(PATH+"FREEZE.md").decode()
    def read(path,rev=PIN):
        raw = blob(path,rev)
        assert any(row.startswith("- "+path+" ") and row.endswith(hashlib.sha256(raw).hexdigest())
                   for row in freeze.splitlines())
        return raw
    pins = json.loads(read(PATH+"pins.json"))
    for path,(rev,sha) in pins.items():
        assert hashlib.sha256(read(path,rev)).hexdigest()==sha
    def install(path,name):
        mod = types.ModuleType(name)
        sys.modules[name] = mod
        exec(compile(read(path,pins[path][0]),path,"exec"),mod.__dict__)
        return mod
    exec(compile(read("morphospace/r4/__init__.py"),"__init__.py","exec"),r4.__dict__)
    for name in ("field","contacts","union"):
        setattr(r4,name,install("morphospace/r4/"+name+".py","morphospace.r4."+name))
    install("research/ms10q-r3-c4/morphospace_sections_s11.py","morphospace_sections_s11")
    trial = types.ModuleType("trial")
    exec(compile(read(PATH+"trial.py"),"trial.py","exec"),trial.__dict__)
    return list(trial.cases())


def run():
    assert __debug__ and Path.cwd()==ROOT
    rows = load()
    assert len(rows)==6
    c = Counter()
    for _,_,plan,slots,_ in rows:
        digest = q1.digest(plan)
        c["attempts"] += 1
        stage = "preflight"
        try:
            r4._start(plan,slots,{})
            stage = "primitives"
            records = r4.field.prepare(plan)
            r4.config(records)
            stage = "contact"
            sample = r4.union.checked(plan,records)
        except ValueError as exc:
            c[stage+" refusal"] += 1
            if str(exc) in ("contact gap","contact unknown"):
                c[str(exc)] += 1
            continue
        finally:
            assert digest==q1.digest(plan)
        c["admitted"] += 1
        for part in plan["parts"]:
            if part["parent"] is None:
                continue
            p = part["points"][0]
            values = [r4.field.distance(r,p) for r in records]
            idx = min(range(len(values)),key=values.__getitem__)
            value,owner = sample(p)
            assert (value,owner)==(values[idx],records[idx]["owner"])
            c["exact"] += 1
            c["interior"] += value<0
            c["common exposed zero"] += value==0 and all(
                min(v for v,r in zip(values,records) if r["owner"]==key)==0
                for key in (part["parent"],part["id"]))
    return c


if __name__=="__main__":
    print(json.dumps(run(),sort_keys=True))
