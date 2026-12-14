"""Synthetic C9 controls and pinned synthetic C6/C7/C23 path."""
import json
from itertools import product
from math import dist
from pathlib import Path
import subprocess
import sys
import types

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT))
import morphospace.r4 as r4
from morphospace.r4 import blend

C6 = "c4d85e082c7330b2c6a12dafb2de27aa9dd0a215"
C7 = "e07733912c66c909793f4c527ddfd26bccb855a4"
C12 = "fcdac53d723c1ec0340b3f839fb73b215d23ad04"
C23 = "b8dfa9c59e340b9f83cf07418d48de37f3808f03"


def module(pin,name):
    path = "morphospace/r4/"+name+".py"
    data = subprocess.check_output(["git","show",pin+":"+path],cwd=ROOT,stderr=subprocess.PIPE)
    m = types.ModuleType("morphospace.r4."+name)
    m.__package__ = "morphospace.r4"
    if name!="__init__":
        setattr(r4,name,m)
    exec(compile(data,path,"exec"),m.__dict__)
    return m


def refuse(fn,*args):
    try:
        fn(*args)
    except ValueError as exc:
        return str(exc)
    raise AssertionError("negative accepted")


def plan(length=8):
    return dict(parts=[
        dict(id="a",parent=None,points=[[0,-4,0],[0,4,0]],radii=[[1,1]]*2),
        dict(id="b",parent="a",points=[[0,0,0],[length,0,0]],radii=[[1,1]]*2)])


W = (1.,1.,0.)
P = [(1+i/64,1+j/64,0.) for i,j in ((-1,-1),(1,1),(-1,1),(1,-1))]
PAIR = ("a","b")


def coupon(length=8, reverse=False, proxy=None):
    records = [dict(owner=name,radius=1.) for name in PAIR]
    if reverse:
        records.reverse()
    def distance(r,p):
        if proxy:
            return proxy(r["owner"],p)
        return p[PAIR.index(r["owner"])]-1
    def hard(p):
        return min(((distance(r,p),r["owner"]) for r in records),key=lambda row:row[0])
    return blend.prepare(plan(length),records,hard,PAIR,W,P,distance)


def strip(contact,n,curved=False):
    k = contact.k
    points = [[],[]]
    indices = []
    displacement = 0.
    for i in range(-n,n+1):
        gap = i*k/n
        for z in (0.,k/16):
            r = (1-z*z)**.5 if curved else 1.
            p = (r+max(gap,0),r+max(-gap,0),z)
            hits = contact.hits((p[0]-k,p[1]-k,z),(p[0]+k,p[1]+k,z))
            assert dist(hits[0],p)<=1.e-12
            displacement = max(displacement,dist(*hits))
            for group,point in zip(points,hits):
                group.append(point)
        if i>-n:
            x = len(points[0])-4
            indices.extend((x,x+1,x+2,x+2,x+1,x+3))
    hard,trial = (blend.angles(group,indices) for group in points)
    if not curved:
        assert abs(hard["max_deg"]-90)<1.e-9
    return dict(hard=hard,trial=trial,max_shift_m=displacement)


def controls():
    c,rev = coupon(),coupon(reverse=True)
    k = c.k
    protected = coupon(length=4)
    for i,j in product(range(-32,33),repeat=2):
        p = (1+k*i/16,1+k*j/16,0.)
        value,owner = c(p)
        test,key = c.proposal(p)
        assert value==min(p[:2])-1 and key==owner
        assert test==rev.proposal(p)[0] and 0<=test-value<=k/4
        if abs(i)<=16:
            assert protected.proposal(p)==protected(p)
    assert c.proposal((1.,1+k/2,4*k))==c((1.,1+k/2,4*k))
    fine = strip(c,16)
    assert fine==strip(c,16) and fine["trial"]["above_30"]==0
    assert strip(c,1)["trial"]["above_30"]==1
    refuse(c.hits,P[1],P[0])
    refuse(c.hits,P[0],P[0])
    refuse(c.proposal,(1,1,float("nan")))
    refuse(coupon,8,False,lambda name,p: p[0]-1 if name=="a" else 1-p[0])
    refuse(coupon,8,False,lambda name,p: p[0]-1 if name=="a" else 1.01-p[0])
    refuse(coupon,8,False,lambda name,p: p[0]-1)
    refuse(blend.angles,[W,W,W],[0,1,2])
    refuse(blend.angles,[W,*P],[0,1,3,0,1,4])
    # Small signed values alone cannot bound the actual root displacement.
    def slow(name,p):
        return ((p[0]-1)*.05 if name=="a" else p[1]-1)
    slow_contact = coupon(proxy=slow)
    assert refuse(slow_contact.hits,(1-2*k,1+k/4,0.),(1+k,1+k/4,0.))=="surface displacement"
    return dict(fine=fine,coarse=strip(c,1),samples=65**2)


def peers():
    field = module(C6,"field")
    module(C12,"contacts")
    union = module(C7,"union")
    api = module(C23,"__init__")
    body = plan()
    records = field.prepare(body)
    sample = union.checked(body,records)
    assert sample.require_contact(PAIR)["kind"]=="overlap"
    contact = sample.protect(body,PAIR,W,P)
    far = plan()
    far["parts"][1]["points"] = [[5,0,0],[8,0,0]]
    distant = field.prepare(far)
    refuse(union.checked,far,distant)
    refuse(union.prepare(distant).protect,far,PAIR,W,P)
    refuse(blend.prepare,body,records,sample,PAIR[::-1],W,P,field.distance)
    refuse(blend.prepare,body,records,sample,PAIR,W,P[:-1],field.distance)
    extra = dict(records[0],owner="c")
    body3 = dict(parts=body["parts"]+[dict(body["parts"][0],id="c")])
    refuse(blend.prepare,body3,[*records,extra],union.prepare([*records,extra]),PAIR,W,P,field.distance)
    cfg = api.config(records)
    stats = {}
    value = api.lattice(cfg,contact,stats)
    for address in product((65536,131072,196608),repeat=3):
        p = tuple(v+cfg["step"]*i for v,i in zip(cfg["origin"],address))
        assert contact(p)==sample(p) and value(*address)==sample(p)[0]
    shifts = []
    for i in range(-16,17):
        q = i*contact.k/16
        p = (1+max(q,0),1+max(-q,0),0.)
        assert sample(p)==contact(p)
        assert sample.witness(p)[:2]==sample(p)
        a,b = contact.hits((p[0]-.05,p[1]-.05,0.),(p[0]+.05,p[1]+.05,0.))
        assert dist(a,p)<=1.e-12
        shifts.append(dist(a,b))
    assert 0<max(shifts)<=contact.k/2
    return dict(fine=strip(contact,16,True),coarse=strip(contact,1,True),
                lattice=stats["samples"],paired=len(shifts),max_shift_m=max(shifts))


if __name__=="__main__":
    assert __debug__
    print(json.dumps(dict(analytic=controls(),synthetic=peers()),sort_keys=True))
