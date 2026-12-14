"""Analytic controls only. Evaluate the sign independently of float hypot."""
from collections import Counter
from fractions import Fraction as F
import hashlib
from itertools import product
import json
from math import factorial, inf, nextafter, ulp
from pathlib import Path
from random import Random

from morphospace.r4 import field as f, baseline


def make(points,radii):
    plan = dict(parts=[dict(id="p",parent=None,points=points,radii=radii,up=(1.,0.,0.))])
    prim = f.prepare(plan)
    assert prim==baseline.prepare(plan)
    return prim


def sign(s,p):
    """-1 and +1 are rational certificates. Return 0 when unresolved."""
    a,b,t,u,v,twist,r,end,length,left,right = s["_data"]
    def dot(origin,axis):
        return sum((F(q)-F(x))*F(k) for q,x,k in zip(p,origin,axis))
    h,k = dot(a,t),dot(b,t)
    if (left is None and h<0) or (right is None and k>0):
        return 1
    w = min(F(1),max(F(0),h/F(length)))
    rx,ry = ((1-w)*F(x)+w*F(y) for x,y in zip(r,end))
    x,y = dot(a,u),dot(a,v)
    angle = F(twist)*w
    err = F(0)
    if angle:
        c,d,term = F(1),F(0),F(1)
        for j in range(1,37):
            term *= angle/j
            if j%2:
                d += term if j%4==1 else -term
            else:
                c += term if j%4==0 else -term
        err = (abs(x)+abs(y))*abs(angle)**37/factorial(37)
        x,y = c*x+d*y,c*y-d*x
    cap = -h/F(left) if h<0 and left else F(0)
    if k>0 and right:
        cap = k/F(right)
    def square(e):
        return (max(0,abs(x)+e)/rx)**2+(max(0,abs(y)+e)/ry)**2+cap**2
    if square(-err)>1:
        return 1
    if (not left and h==0) or (not right and k==0):
        return 0
    return -1 if square(err)<1 else 0


def controls():
    short, = make([[0,0,0],[0,0,1e-6]],[[1,.01],[.01,1]])
    x = (.74755,0.,2.5499999999999994e-7)
    rec = f.witness(short,x)
    assert sign(short,x)==1 and rec["value"]==baseline.distance(short,x)<0
    assert rec["kind"]=="unknown" and rec["lower"]<=0<=rec["upper"]
    assert not f.interior(short,x)
    lo,hi = (-.01,-.01,-1e-6),(.01,.01,2e-6)
    assert all(f.distance(short,p)>0 for p in product(*zip(lo,hi)))
    assert f.interior(short,(0,0,5e-7))
    a,b = f.bounds(short,lo,hi)
    assert a<0<b
    assert f.bounds(short,(-.001,-.001,4e-7),(.001,.001,6e-7))[1]<0
    assert f.bounds(short,(-.1,-.1,-.2),(.1,.1,-.1))[0]>0
    circle, = make([[0.,0.,0.],[0.,0.,2.]],[[1.,1.]]*2)
    for x in (nextafter(1.,0.),1.,nextafter(1.,inf)):
        assert f.witness(circle,(x,0.,1.))["kind"]=="unknown"
    for p in ((0.,0.,0.),(0.,0.,2.)):
        assert f.witness(circle,p)["kind"]=="unknown"
    for l,h in [((1,0,0),(0,0,0)),((0,0,0),(inf,0,0)),((0,0),(.1,.1))]:
        try:
            f.bounds(circle,l,h)
        except ValueError:
            continue
        raise AssertionError("invalid input")
    assert f.bounds(circle,(-1e308,)*3,(1e308,)*3)==(-inf,inf)
    far = 2.**26
    translated, = make([[far,far,far],[far,far,far+8*ulp(far)]],[[1.,.5]]*2)
    assert f.interior(translated,(far,far,far+4*ulp(far)))
    cap,tail = make([[0.,0.,0.],[0.,0.,1.],[0.,0.,1.+2**-20]],[[.5,.25]]*3)
    assert f.interior(cap,(0.,0.,1.+2**-22))
    assert f.witness(cap,(0.,0.,1.+2**-21))["kind"]=="unknown"
    assert f.witness(cap,(0.,0.,1.+2**-20))["kind"]=="outside"
    slope = (f.distance(cap,(0.,0.,1.+2**-21))-f.distance(cap,(0.,0.,1.)))*2**21
    assert slope==524288
    bent = make([[0.,0.,0.],[.2,.3,1.],[.3,.4,1.01],[1.,0.,2.]],
                [[.1,.2],[.4,.15],[.1,.3],[.3,.4]])
    # Adversarial coefficients in a synthetic record exercise a large twist.
    data = short["_data"]
    twisted = dict(short,_data=data[:5]+(3.141592653589793,)+data[6:])
    return [circle,short,translated,cap,tail,twisted,*bent],rec,slope


def run():
    src = Path(baseline.__file__).read_bytes()
    assert hashlib.sha256(src).hexdigest()=="8d49fda97d33584d1fb2bb18ba9571455c5cbb8fb2e6ee95bc78484c718c97b2"
    assert Path(f.__file__).read_bytes().startswith(src)
    records,old,slope = controls()
    rng = Random(4206)
    counts = Counter()
    for s in records:
        a,b = s["_data"][:2]
        for j in range(96):
            g = rng.random()
            q = tuple((1-g)*x+g*y+rng.uniform(-1,1)*s["radius"]*(j%5)
                      for x,y in zip(a,b))
            record = f.witness(s,q)
            assert record["value"]==baseline.distance(s,q)
            kind = record["kind"]
            counts[kind] += 1
            if kind=="inside":
                assert sign(s,q)==-1 and record["margin"]>0
            elif kind=="outside":
                assert sign(s,q)==1 and record["lower"]>0
            side = (0.,1e-9,.01,.3)[j%4]
            lo,hi = [tuple(x+d*side for x in q) for d in (-1,1)]
            low,high = f.bounds(s,lo,hi)
            counts["excluded" if low>0 else "contained" if high<0 else "undecided"] += 1
            for x in [q,*product(*zip(lo,hi))]:
                assert low<=f.distance(s,x)<=high
                if low>0 or high<0:
                    assert sign(s,x)==(1 if low>0 else -1)
                counts["box_samples"] += 1
    return dict(counts=counts,rounding=old,cap_slope=slope)


if __name__=="__main__":
    assert __debug__
    print(json.dumps(run(),sort_keys=True,indent=2,allow_nan=False))
