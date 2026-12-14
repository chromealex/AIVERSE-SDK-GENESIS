"""Local Git peer snapshot, never modifies an owner tree. Synthetic inputs only."""
from copy import deepcopy
from math import inf, nan, nextafter
from random import Random
import json
import subprocess
import sys
import types
from morphospace import r4
from morphospace.r4 import union

PINS = {
    "field":"c4d85e082c7330b2c6a12dafb2de27aa9dd0a215",
    "contacts":"fcdac53d723c1ec0340b3f839fb73b215d23ad04",
    "blend":"db0f20d350b69c6498f4446ee9ff32f2079b8e59",
    "tree":"1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0",
    "refine":"560a38d228cf65481e418e44923d958e4eee1633",
    "extract":"4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5",
    "attribution":"1a30c1c5e6715ed628a2d2ef6daa843130738243",
    "__init__":"de882ba9f2a9c6991e022481ab760a46121b5694",
}


def stage():
    for name,pin in PINS.items():
        path = "morphospace/r4/"+name+".py"
        code = subprocess.check_output(["git","show",pin+":"+path])
        if name=="__init__":
            module = r4
        else:
            module = types.ModuleType("morphospace.r4."+name)
            sys.modules[module.__name__] = module
            setattr(r4,name,module)
        exec(compile(code,path,"exec"),module.__dict__)


def rejects(fn,*args,reason=None):
    try:
        fn(*args)
    except ValueError as exc:
        if reason:
            assert reason==str(exc), str(exc)
    else:
        raise AssertionError("invalid input accepted")


def bar(name,start,end,r=1.,parent=None):
    return dict(id=name,parent=parent,points=[list(start),list(end)],
                radii=[[r,r],[r,r]],color=[.25,.5,.75,1.])


def exact():
    # A distant thin branch, a concentric hidden source, many BVH levels.
    rows = [bar(str(i),(3*i,0,-1),(3*i,0,1),.25) for i in range(32)]
    thin_part = bar("thin",(2,1,-1),(2,1,1),.00002)
    rows.append(bar("nested",(0,0,-.5),(0,0,.5),.05))
    curve = bar("curve",(-3,-1,0),(-2,1,0))
    curve["points"].append([-1,1,1])
    curve["radii"] = [[.1,.3],[.2,.15],[.15,.22]]
    rows.append(curve)
    rejects(r4.field.prepare,dict(parts=rows+[thin_part]))  # too thin for global extent
    thin = union.prepare(r4.field.prepare(dict(parts=[thin_part])))
    prim = r4.field.prepare(dict(parts=rows))
    saved = deepcopy(prim)
    counts = [0]
    def distance(rec,p):
        counts[0] += 1
        return r4.field.distance(rec,p)
    sample = union._Union(prim,distance)
    public = union.prepare(prim)
    rng = Random(31)
    points = [(rng.uniform(-5,96),rng.uniform(-2,2),rng.uniform(-2,2)) for _ in range(2048)]
    points += [(x,0,0) for x in (0.,.05,.25,1.5,nextafter(1.5,0),nextafter(1.5,inf))]
    points += [(2,1+y,0) for y in (0.,.00001,.00003)]
    points += [r[k] for r in prim for k in ("lo","hi")]
    for p in points:
        brute = min((r4.field.distance(r,p),i,r["owner"]) for i,r in enumerate(prim))
        assert sample(p)==public(p)==(brute[0],brute[2])
        assert public.witness(p)[:3]==(brute[0],brute[2],brute[1])
    assert public((0,0,0))==(-.25,"0")
    assert public((.05,0,0))[0]<0  # no internal zero on the nested surface
    assert thin((2,1,0))==(-.00002,"thin")
    assert thin((2,1.00001,0))[0]<0<thin((2,1.00003,0))[0]
    assert public((1.5,0,0))[1]=="0" and public.witness((1.5,0,0))[-1]==0
    assert public((nextafter(1.5,inf),0,0))[1]=="1"
    ties = union.prepare([dict(prim[0],owner=str(i)) for i in reversed(range(16))])
    assert ties.witness((0,0,0))==(-.25,"15",0,0.)
    assert ties((0,0,0))==(-.25,"15")
    assert counts[0]<len(prim)*len(points)
    assert prim==saved
    for bad in ([],None,[{}],[dict(prim[0],owner="")],[dict(prim[0],radius=0)],
                [dict(prim[0],lo=prim[0]["hi"])],
                [dict(prim[0],lo=(inf,1,1))],[dict(prim[0],lo=(2,2,2))]):
        rejects(union.prepare,bad)
    for p in ((0,0,nan),(0,0,True),(),(0,0,10**500)):
        rejects(public,p)
    rejects(union._Union(prim,lambda *_:nan),(0,0,0))
    return dict(queries=len(points),primitives=len(prim),calls=counts[0],
                exhaustive=len(prim)*len(points),mismatches=0)


def contact():
    a = bar("z",(-3,0,0),(3,0,0))
    b = bar("a",(0,-3,0),(0,3,0),parent="z")
    plan = dict(parts=[a,b])
    prim = r4.field.prepare(plan)
    f = union.checked(plan,prim)
    assert max(f.require_contact(("z","a"))["values"])<0
    assert f((0,0,0))==(-1.,"z") and f((1,1,0))==(0.,"z")
    assert f((1,0,0))[0]<0  # one primitive zero, other strictly negative
    assert union.prepare(prim[::-1])((1,1,0))==(0.,"a")
    renamed = union.prepare([dict(rec,owner=str(i)) for i,rec in enumerate(prim)])
    assert renamed((1,1,0))==(0.,"0")
    dup = union.prepare([prim[0],prim[0]])
    assert dup.witness((0,0,0))[-1] is None
    d = 1/64
    probes = [(1+x*d,1+y*d,0) for x,y in ((-1,-1),(1,1),(1,-1),(-1,1))]
    protected = f.protect(plan,("z","a"),(1,1,0),probes)
    for p in probes+[(1,1,0),(1,1+d,0)]:
        assert protected(p)==f(p)
        value,owner = protected.proposal(p)
        assert owner==f(p)[1] and 0<=value-f(p)[0]<=protected.k/4
    rejects(f.protect,plan,("z","a"),(0,0,0),probes)
    rejects(union.checked,plan,prim[::-1])
    for y,reason in ((4.,"gap"),(2.,"unknown")):
        remote = bar("a",(-3,y,0),(3,y,0),parent="z")
        case = dict(parts=[a,remote])
        pr = r4.field.prepare(case)
        sampler = union.prepare(pr)
        assert sampler((0,y/2,0))[0]==y/2-1
        rejects(union.checked,case,pr,reason="contact "+reason)
        rejects(r4.build,case,reason="contact "+reason)
        rejects(sampler.protect,case,("z","a"),(1,1,0),probes,reason="contact "+reason)
        rejects(union.checked,dict(parts=[a,dict(remote,parent=None)]),pr,reason="contact "+reason)
    touching = nextafter(2.,inf)
    close = bar("a",(-3,touching,0),(3,touching,0),parent="z")
    case = dict(parts=[a,close])
    pr = r4.field.prepare(case)
    assert union.prepare(pr)((0,touching/2,0))[0]>0
    rejects(union.checked,case,pr)
    return dict(gap="refused",tangent="unknown",hard_min_unchanged=True)


def path():
    plan = dict(parts=[bar("x",(-1,0,0),(1,0,0),.5)])
    stats = {}
    surface = r4.build(plan,stats=stats)
    assert set(surface["faceParts"])=={"x"}
    assert not surface["joins"]
    assert stats["stage"]=="surface"
    return {k:stats[k] for k in ("nodes","leaves","samples","triangles")}


if __name__=="__main__":
    stage()
    print(json.dumps(exact(),sort_keys=True),flush=True)
    print(json.dumps(contact(),sort_keys=True),flush=True)
    print(json.dumps(path(),sort_keys=True))
    a = bar("p",(-1,0,0),(.25,0,0),.5)
    b = bar("q",(0,0,0),(1,0,0),.5,parent="p")
    both = dict(parts=[a,b])
    union.checked(both,r4.field.prepare(both))
    surface = r4.build(both)
    assert len(surface["joins"])==1 and set(surface["faceParts"])=={"p","q"}
    assert surface==r4.build(deepcopy(both))
    print("repeat paired weld",len(surface["faceParts"]))
    hidden = bar("other",(-.75,0,0),(0,0,0),.25,parent="p")
    rejects(r4.build,dict(parts=[a,hidden]),reason="R4 attribution: swallowed source")
    print("swallowed owner refused")
