"""R4.1 controls only, no roster inputs."""
from hashlib import sha256
from pathlib import Path
from math import dist, nextafter
from copy import deepcopy
from itertools import islice
from morphospace.r4 import contacts, field, union
import old
from proof import verify
from controls import cylinder

assert sha256(Path(old.__file__).read_bytes()).hexdigest() == (
    '2925e7a309cf5a093ee5022809b8605b8dbca3f9c224504c96f1b9d9653143c2')
box = dict(lo=(0.,)*3, hi=(1.,)*3, radius=.08)
rows = [dict(box,owner=i) for i in "aab"]
calls = []


def positive(r,p):
    calls.append((r is rows[0],p))
    return 0.


def sphere(r,p):
    return dist(p,(.125,)*3)-.08


assert contacts.prepare(rows,positive)(("a","b"))["kind"]=="unknown"
assert len(calls)==2*(54+4096)
assert [c[0] for c in calls[108::2]]==[True,False]*2048
assert list(islice(contacts._centres(box["lo"],box["hi"]),9))[1:]==[
    tuple(.75 if i & b else .25 for b in (1,2,4)) for i in range(8)]
assert old.prepare(rows,sphere)(("a","b"))["kind"]=="unknown"
assert contacts.prepare(rows,sphere)(("a","b"))["point"]==(.125,)*3
edge = dict(box,owner="a",lo=(nextafter(1.,0.),)*3)
assert contacts.prepare([edge,rows[-1]],positive)(("a","b"))["kind"]=="unknown"


def check(parts,expected,baseline):
    plan = dict(parts=parts)
    prim = field.prepare(plan)
    snapshot = deepcopy(prim)
    pair = tuple(p["id"] for p in parts)
    first = old.prepare(prim,field.distance)(pair)
    assert first["kind"]==baseline
    row = contacts.prepare(prim)(pair)
    assert row["kind"]==expected and row==contacts.prepare(prim,field.distance)(pair)
    assert verify(prim,pair,row,field.distance)
    if baseline!="unknown":
        assert row==first
    if len(parts)==2:
        parts[1]["parent"]="a"
        report = union.diagnose(plan,prim)
        assert len(report)==1 and report[0]==dict(row,owners=pair)
        try:
            union.checked(plan,prim)
        except ValueError as exc:
            assert str(exc)=="contact "+expected and expected!="overlap"
        else:
            assert expected=="overlap"
    assert prim==snapshot
    return row


thin = check([cylinder("a",r=(.01,1.)),cylinder("b",.25,r=(1.,1.))],
             "overlap","unknown")
assert thin["point"]==(0.,0.,0.)
for x,k in ((1.,"unknown"),(2.,"gap"),(.25,"overlap")):
    check([cylinder("a"),cylinder("b",x)],k,k)
check([cylinder("a"),cylinder("b",r=(.1,.1)),cylinder("c")],"overlap","overlap")
check([cylinder("a"),cylinder("b",.75),cylinder("c",1.5)],"gap","gap")
print("interval", hasattr(field,"interior"), "budget 4096 OK, strict replay OK", thin["values"])
