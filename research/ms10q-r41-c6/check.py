"""Synthetic only. C25 verifies signs using exact rational projections."""
import hashlib
from collections import Counter
from fractions import Fraction as F
from itertools import product
import json
from math import inf, nextafter, ulp
from pathlib import Path
from random import Random

from morphospace.r4 import field as f, refine
import proof
from morphospace.r4 import baseline


def make(points,radii):
    plan = dict(parts=[dict(id="p",parent=None,points=points,radii=radii,up=(1.,0.,0.))])
    records = f.prepare(plan)
    assert records==baseline.prepare(plan)
    return records


def reject(fn,*args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("invalid input accepted")


def audit():
    src = Path(baseline.__file__).read_bytes()
    assert hashlib.sha256(src).hexdigest()=="8d49fda97d33584d1fb2bb18ba9571455c5cbb8fb2e6ee95bc78484c718c97b2"
    assert Path(f.__file__).read_bytes().startswith(src)
    short, = make([[0,0,0],[0,0,1e-6]],[[1,.01],[.01,1]])
    raw = (.74755,0.,2.5499999999999994e-7)
    assert F(raw[0]) > 1+(F(.01)-1)*F(raw[2])/F(1e-6)
    w = f.witness(short,raw)
    assert w["value"]<0 and w["kind"]=="unknown" and not proof.interior(short,raw)
    assert not f.interior(short,raw)
    assert f.interior(short,(0,0,5e-7))
    near = (0,0,-1e-12)
    assert f.classify(short,near)=="outside"
    decide = refine.prepare([short],dict(samples_per_radius=4))
    center = (0.,0.,5e-7)
    for side in (1e-5,1.25e-7):
        corners = [tuple(x+k*side/2 for x,k in zip(center,signs))
                   for signs in product((-1,1),repeat=3)]
        values = [f.distance(short,p) for p in corners]
        action = decide(center,side,values)
        lo,hi = f.bounds(short,corners[0],corners[-1])
        if side>1e-6:
            assert action=="split" and lo<0<hi and min(values)>0
        else:
            assert hi<0 and action=="leaf"
    circle, = make([[0.,0.,0.],[0.,0.,2.]],[[1.,1.]]*2)
    for x in (nextafter(1.,0.),1.,nextafter(1.,inf)):
        assert f.classify(circle,(x,0.,1.))=="unknown"
    assert f.classify(circle,(0.,0.,0.))=="unknown"
    assert f.classify(circle,(0.,0.,2.))=="unknown"
    reject(f.bounds,circle,(1,0,0),(0,0,0))
    reject(f.witness,circle,(inf,0,0))
    reject(f.witness,circle,(0,0))
    far = 2.**26
    translated, = make([[far,far,far],[far,far,far+8*ulp(far)]],[[1.,.5]]*2)
    assert f.interior(translated,(far,far,far+4*ulp(far)))
    one, = make([[far,far,far],[far,far,far+ulp(far)]],[[1.,.5]]*2)
    assert all(not f.interior(one,p) for p in one["_data"][:2])
    bent = make([[0.,0.,0.],[.2,.3,1.],[.3,.4,1.01],[1.,0.,2.]],
                [[.1,.2],[.4,.15],[.1,.3],[.3,.4]])
    assert any(p["_data"][5] for p in bent)
    cap = make([[0.,0.,0.],[0.,0.,1.],[0.,0.,1.+2**-20]],[[.5,.25]]*3)[0]
    assert f.interior(cap,(0.,0.,1.+2**-22))
    assert f.classify(cap,(0.,0.,1.+2**-21))=="unknown"
    assert f.classify(cap,(0.,0.,1.+2**-20))=="outside"
    # Difference quotient in the short cap exceeds one by many orders.
    slope = (f.distance(cap,(0.,0.,1.+2**-21))-f.distance(cap,(0.,0.,1.)))*2**21
    assert slope>1
    counts = Counter()
    rng = Random(4106)
    for p in [circle,short,translated,one,cap,*bent]:
        a,b = p["_data"][:2]
        for j in range(120):
            g = rng.random()
            q = tuple((1-g)*x+g*y+rng.uniform(-1,1)*p["radius"]*(j%3)
                      for x,y in zip(a,b))
            record = f.witness(p,q)
            assert record["value"]==baseline.distance(p,q)
            assert record["lower"]<=record["value"]<=record["upper"]
            inside = proof.interior(p,q) and all(l<x<h for l,x,h in zip(p["lo"],q,p["hi"]))
            kind = record["kind"]
            counts[kind] += 1
            if kind=="inside":
                assert inside and record["margin"]>0
            elif kind=="outside":
                assert not inside and record["lower"]>0
            side = (0.,1e-9,.01,.3)[j%4]
            lo,hi = [tuple(x+sign*side for x in q) for sign in (-1,1)]
            low,high = f.bounds(p,lo,hi)
            for x in [q,*product(*zip(lo,hi))]:
                assert low<=f.distance(p,x)<=high
                counts["box_samples"] += 1
    return dict(counts=counts,false_negative_rounding=w,cap_slope=slope)


if __name__=="__main__":
    assert __debug__
    print(json.dumps(audit(),sort_keys=True,indent=2,allow_nan=False))
