"""Synthetic C7 contact tests with the C23 control modules or pinned overlays."""
from copy import deepcopy
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys
import types
from unittest.mock import patch
from morphospace import r4, q1
from morphospace.r4 import union

CONTROL = "35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
FOLDER = "research/ms10q-r4-c23/"


def read(rev, path):
    return subprocess.check_output(["git", "show", rev+":"+path])


def load(name, data):
    mod = types.ModuleType(name)
    sys.modules[name] = mod
    exec(compile(data,name,"exec"),mod.__dict__)
    return mod


def stage(extra):
    pins = json.loads(read(CONTROL,FOLDER+"pins.json"))
    for name in ("field","contacts","tree","refine","extract","attribution"):
        path = "morphospace/r4/"+name+".py"
        rev, digest = pins[path]
        data = read(extra.get(name,rev),path)
        if name not in extra:
            assert sha256(data).hexdigest()==digest
        setattr(r4,name,load("morphospace.r4."+name,data))


def bar(key, y=0, left=-1, right=1, radius=.5, parent="root"):
    return dict(id=key,parent=parent,points=[[left,y,0],[right,y,0]],
                radii=[[radius,radius]]*2,color=[.1,.2,.3,1.])


def reject(call):
    try:
        call()
    except ValueError as exc:
        return str(exc)
    raise AssertionError("unexpected pass")


def certificate():
    return load("proof", read("27cd1c1801bdb2437ca95818cca703b05f906601",
                              "research/ms10q-r41-c25/proof.py")).verify


def audit():
    root = bar("root",parent=None)
    plan = dict(parts=[root,bar("gap",3),bar("inside",.25),bar("touch",1)])
    before = q1.digest(plan)
    prim = r4.field.prepare(plan)
    report = []
    assert reject(lambda: union.checked(plan,prim,report=report))=="contact gap"
    assert tuple(report)==union.diagnose(plan,prim)
    assert [r["kind"] for r in report]==["gap","overlap","unknown"]
    assert before==q1.digest(plan)
    assert [r["owners"] for r in report]==[("root",p["id"]) for p in plan["parts"][1:]]
    verify = certificate()
    for record in report:
        assert verify(prim,record["owners"],record,r4.field.distance)
    proof = report[1]
    sample = union.prepare(prim)
    assert sample.require_contact(proof["owners"])==proof
    for change in (dict(indices=(2,0)),dict(indices=(0,-1)),dict(values=(-5,-5)),
                   dict(point=(0,.5,0)),dict(point=(0,float("nan"),0)),
                   dict(values=(0,0)),dict(kind="unknown"),dict(kind="invalid")):
        with patch.object(r4.contacts,"prepare",return_value=lambda _:dict(proof,**change)):
            reject(lambda: sample.require_contact(proof["owners"]))
    roots = dict(parts=[root,bar("next",.75,parent=None),bar("far",1.5,parent=None)])
    union.checked(roots,r4.field.prepare(roots))
    roots["parts"][-1] = bar("away",4,parent=None)
    assert reject(lambda: union.checked(roots,r4.field.prepare(roots)))=="contact gap"
    print("all three outcomes retained, eight forged records refused, root connectivity checked")


def surfaces():
    a = bar("root",right=.25,parent=None)
    b = bar("branch",left=0)
    plan = dict(parts=[a,b])
    before = q1.digest(plan)
    sample = union.checked(plan,r4.field.prepare(plan))
    assert len(sample.contacts)==1 and sample.witness((.125,.5,0))[3]==0
    out = r4.build(plan)
    assert len(out["joins"])==1 and set(out["faceParts"])=={"root","branch"}
    assert out==r4.build(deepcopy(plan)) and q1.digest(plan)==before
    print("partial coincidence repeat",len(out["faceParts"]),"faces, one seam")
    for child in (dict(a,id="second",parent="root"),
                  bar("buried",left=-.75,right=0,radius=.25)):
        case = dict(parts=[a,child])
        stats = {}
        union.checked(case,r4.field.prepare(case))
        reason = reject(lambda: r4.build(case,stats=stats))
        assert stats["stage"]=="attribution", reason
    print("identical and buried refused at attribution")


def conventional():
    # Geometry from C23 synthetic cylinder control.
    root = bar("root",radius=.16,parent=None)
    child = bar("other",radius=.16)
    root["points"] = [[0.,0.,0.],[0.,0.,.72]]
    child["points"] = [[0.,0.,.48],[0.,0.,1.2]]
    plan = dict(parts=[root,child])
    sample = union.checked(plan,r4.field.prepare(plan))
    assert sample.witness((.16,0.,.6))[3]==0
    stats = {}
    try:
        out = r4.build(plan,stats=stats)
    except ValueError as exc:
        assert stats["stage"]=="attribution"
        print("control coincidence refused",str(exc))
    else:
        assert set(out["faceParts"])=={"root","other"} and len(out["joins"])==1
        assert out==r4.build(deepcopy(plan))
        print("control coincidence accepted twice",len(out["faceParts"]))


if __name__=="__main__":
    stage(json.loads(Path(sys.argv[1]).read_text()) if len(sys.argv)>1 else {})
    audit()
    surfaces()
    conventional()
