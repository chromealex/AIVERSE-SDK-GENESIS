"""Synthetic numerical audit. No reference inputs or asset export."""
from copy import deepcopy
from functools import lru_cache
from itertools import product
import json
from math import cos, dist, floor, hypot, inf, nextafter, sin, tau
from random import Random

from morphospace import sections
from morphospace.r4 import field, union, tree, refine


def tube(points,radii,owner="x",up=(1,0,0)):
    return dict(id=owner,parent=None,points=points,radii=radii,up=up)


def compile_parts(*parts):
    plan = dict(parts=list(parts))
    before = deepcopy(plan)
    result = field.prepare(plan)
    assert plan==before and result==field.prepare(plan)
    return result


def reject(fn,*args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("invalid input accepted")


def lattice(fn,h):
    @lru_cache(None)
    def value(x,y,z):
        return fn((x*h,y*h,z*h))

    def sample(p):
        cell = [floor(x/h) for x in p]
        f = [x/h-i for x,i in zip(p,cell)]
        result = 0.
        for bits in product(range(2),repeat=3):
            weight = 1.
            for bit,t in zip(bits,f):
                weight *= t if bit else 1-t
            result += weight*value(*(i+b for i,b in zip(cell,bits)))
        return result
    return sample


def contour_error(fn):
    # Ellipse (2,1) at z=0. Fixed half-ray offsets exclude lattice axes.
    worst = relative = 0.
    for i in range(64):
        theta = tau*(i+.5)/64
        x,y = cos(theta),sin(theta)
        exact = 1/hypot(x/2,y)
        lo,hi = 0.,3.
        assert fn((0,0,0))<0<fn((hi*x,hi*y,0))
        for _ in range(48):
            m = (lo+hi)/2
            if fn((m*x,m*y,0))<0:
                lo = m
            else:
                hi = m
        worst = max(worst,abs(lo-exact))
        relative = max(relative,abs(lo/exact-1))
    return dict(max_m=worst,max_relative=relative)


def analytic():
    points = [[0,0,-2],[0,0,2]]
    cylinder = tube(points,[[1.,1.]]*2)
    circle, = compile_parts(cylinder)
    rng = Random(486)
    worst = 0.
    for _ in range(2048):
        p = x,y,z = [rng.uniform(-4,4) for _ in range(3)]
        radial,axial = hypot(x,y)-1,abs(z)-2
        exact = min(max(radial,axial),0)+hypot(max(0,radial),max(0,axial))
        worst = max(worst,abs(field.distance(circle,p)-exact))
    assert worst<1e-12
    ellipse = tube(points,[[2.,1.]]*2)
    e, = compile_parts(ellipse)
    d = lambda p: field.distance(e,p)
    assert d((0,0,0))==-1 and d((0,1,0))==d((2,0,0))==d((0,0,2))==0
    assert abs(d((3,0,0))-1)<1e-12  # exterior AABB bound
    assert d((1.75,0,0))==-.125  # Euclidean signed distance is -.25
    rotated, = compile_parts(dict(ellipse,up=(0,1,0)))
    assert field.distance(rotated,(0,2,0))==0
    taper, = compile_parts(tube(points,[[.5,.5],[1.5,1.5]]))
    assert field.distance(taper,(1.,0,0))==0
    # Analytic orthogonal projection to the sloping line in the axial plane.
    taper_error = abs(field.distance(taper,(1.25,0,0))-.25/hypot(1,.25))
    ppm = 1e-5
    short = [[0,0,0],[0,0,1]]
    for r in (ppm,nextafter(ppm,inf)):
        compile_parts(tube(short,[[r,r]]*2))
    reject(compile_parts,tube(short,[[nextafter(ppm,0),ppm]]*2))
    reject(compile_parts,tube([[0,0,0]]*2,[[1,1]]*2))
    reject(compile_parts,tube(short,[[1,1]]*2,up=(0,0,0)))
    reject(compile_parts,cylinder,cylinder)
    reject(field.prepare,dict(parts=[]))
    reject(field.distance,e,(0,0,inf))
    reject(field.distance,e,(1,0))
    compile_parts(dict(cylinder,up=(0,0,1)))
    raw = contour_error(d)
    assert raw["max_m"]<1e-12
    return dict(circle_max_m=worst,ellipse_axis_error_m=.125,taper_error_m=taper_error,
                raw=raw,grid={str(h):contour_error(lattice(d,h)) for h in (.5,.25,.125)})


def joints():
    p = tube([[0,0,-2],[0,0,0],[2,0,0]],[[.5,.25]]*3,up=(0,1,0))
    primitives = compile_parts(p)
    sample = union.prepare(primitives)
    assert sample((0,0,0))[0]<0
    reverse = union.prepare(compile_parts(dict(p,points=p["points"][::-1])))
    residual = max(abs(reverse(q)[0]-sample(q)[0])
                   for q in product((-1.,0.,.1,.5),repeat=3))
    assert residual<1e-12
    ring = sections.rings(p)
    joint = next(row for row in ring if row["station"]==1.)
    bend = max(abs(sample(x)[0]) for x in joint["points"])
    line = tube([[0,0,0],[0,0,1],[0,0,2]],[[.2,.1]]*3)
    straight = union.prepare(compile_parts(line))
    assert straight((0,0,1))[0]<0 and straight((0,0,0))[0]==0
    assert straight((0,0,2))[0]==0 and straight((0,0,2.1))[0]>0
    parts = [tube([[i,0,0],[i,0,2]],[[.2,.1]]*2,str(i)) for i in range(12)]
    ps = compile_parts(*parts)
    combined = union.prepare(ps)
    rng = Random(490)
    for _ in range(512):
        q = rng.uniform(-3,15),rng.uniform(-1,1),rng.uniform(-3,4)
        vals = []
        for j,s in enumerate(ps):
            v = field.distance(s,q)
            gap = hypot(*(max(0,l-x,x-h) for l,x,h in zip(s["lo"],q,s["hi"])))
            assert gap==0 or v>=gap
            vals.append((v,j,s["owner"]))
        v,_,k = min(vals)
        assert combined(q)==(v,k)
    return dict(reversal_max_m=residual,bend_station_field_residual_m=bend,union_queries=512)


def adaptive():
    primitives = compile_parts(tube([[0,0,-1],[0,0,1]],[[1,1]]*2))
    sample = union.prepare(primitives)
    config = dict(origin=(-4.,)*3,step=8/2**18,depth=18,samples_per_radius=4,
                  max_nodes=1000000,max_leaves=250000,max_samples=1500000,max_triangles=900000)
    @lru_cache(None)
    def value(i,j,k):
        return sample(tuple(-4+t*config["step"] for t in (i,j,k)))[0]
    leaves = tree.build(config,value,refine.prepare(primitives,config))
    assert leaves and all(h*config["step"]<=.25 for i,j,k,h in leaves)
    return dict(leaves=len(leaves),samples=value.cache_info().currsize)


if __name__=="__main__":
    assert __debug__
    print(json.dumps(dict(analytic=analytic(),joints=joints(),adaptive=adaptive()),
                     indent=2,sort_keys=True,allow_nan=False))
