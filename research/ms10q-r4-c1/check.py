"""Synthetic tests only. No reference data or native simulation."""
import csv
from itertools import product
from math import dist
import random
import sys
from morphospace.r4 import tree, refine

def reject(message,fn,*args):
    try:
        fn(*args)
    except ValueError as exc:
        assert message in str(exc),str(exc)
        return
    raise AssertionError("unexpected pass")

def config(depth=4):
    return dict(origin=(0.,)*3,step=1.,depth=depth,max_nodes=1000000,max_leaves=250000,
                max_samples=1500000,max_triangles=900000,samples_per_radius=4)

def zero(*args):
    return 0.

def tip(center,size,values):
    return "split" if size>1 and all(x-size/2<=7<x+size/2 for x in center) else "leaf"

def oracle(leaves,depth):
    idx=tree.Index(leaves,depth)
    backwards=tree.Index(reversed(leaves),depth)
    n=2**depth
    for p in product(range(-1,n+1),repeat=3):
        expected=[c for c in leaves if all(c[i]<=p[i]<c[i]+c[3] for i in range(3))]
        assert len(expected)<=1 and idx.locate(*p)==next(iter(expected),None)
    ratio=1
    for c in leaves:
        for i in range(3):
            for side in (-1,1):
                expected={b for b in leaves if (c[i]+c[3]==b[i] if side>0 else b[i]+b[3]==c[i])
                          and all(max(c[j],b[j])<min(c[j]+c[3],b[j]+b[3]) for j in range(3) if j!=i)}
                found=idx.neighbors(c,i,side)
                assert found==backwards.neighbors(c,i,side)
                assert len(found)==len(expected) and set(found)==expected
                for b in found:
                    assert c in idx.neighbors(b,i,-side)
                    ratio=max(ratio,c[3]/b[3])
    return int(ratio)

def exercise(fn,decide,depth):
    data=fn(config(depth),zero,decide)
    assert data==fn(config(depth),zero,decide)
    return data,oracle(data,depth)

def children(c,h,v):
    return "split" if h>1 else "leaf"

def limits():
    cfg=dict(config(1),max_nodes=9,max_leaves=8)
    expected=[(k&1,(k>>1)&1,k>>2,1) for k in range(8)]
    def bits(center,size,values):
        if size==2:
            assert center==(1.,1.,1.) and values==tuple(range(0,16,2))
        return children(center,size,values)
    assert tree.build(cfg,lambda x,y,z:x+2*y+4*z,bits)==expected
    for field in ("max_nodes","max_leaves"):
        reject(field,tree.build,dict(cfg,**{field:cfg[field]-1}),zero,children)
    reject("max_leaves",tree.build_balanced,dict(config(),max_leaves=91),zero,tip)
    reject("depth",tree.build,config(0),zero,lambda *a:"split")
    reject("nonfinite",tree.build,cfg,lambda *a:float("nan"),children)
    reject("decision",tree.build,cfg,zero,lambda *a:"unknown")
    reject("world",tree.build,dict(cfg,step=0.),zero,children)
    assert tree.build(cfg,zero,lambda *a:"skip")==[]
    for cells in ([(0,0,0,1)]*2,[(0,0,0,1),(0,0,0,2)],[(0,0,0,2),(1,1,1,1)]):
        reject("overlap",tree.Index,cells,1)
    reject("unaligned",tree.Index,[(1,0,0,2)],2)
    reject("integer",tree.Index,[(True,0,0,1)],2)
    reject("side",tree.Index(expected,1).neighbors,expected[0],0,0)
    reject("unknown",tree.Index([],1).neighbors,expected[0],0,1)

def sphere(cfg):
    origin=cfg["origin"]
    def value(i,j,k):
        return dist(tuple(origin[a]+cfg["step"]*x for a,x in enumerate((i,j,k))),(0,0,0))-.47
    return value

def analytic(out):
    cfg=dict(config(18),origin=(-1.,)*3,step=2./2**18)
    field=sphere(cfg)
    support=dict(lo=(-.47,)*3,hi=(.47,)*3,radius=.47)
    decide=refine.prepare([support],cfg)
    assert all(field(*p)>0 for p in product((0,2**18),repeat=3))
    leaves=tree.build(cfg,field,decide)
    assert leaves==tree.build_balanced(cfg,field,decide)
    assert leaves and max(c[3]*cfg["step"] for c in leaves)<=.47/4
    idx=tree.Index(leaves,18)
    assert idx.locate(2**17,2**17,2**17)
    assert idx.locate(0,0,0) is None
    reject("depth",tree.build,dict(cfg,step=.5,depth=2),
           sphere(dict(cfg,step=.5)),decide)
    out.writerow(["sphere",len(leaves),1])
    return cfg,field,leaves

def main():
    out=csv.writer(sys.stdout,lineterminator="\n")
    out.writerow(["case","leaves","max_face_ratio"])
    limits()
    for fn in (tree.build,tree.build_balanced):
        leaves,ratio=exercise(fn,tip,4)
        assert sum(c[3]**3 for c in leaves)==16**3
        assert ratio==(8 if fn==tree.build else 2)
        out.writerow([fn.__name__,len(leaves),ratio])
    for seed in range(4):
        rng=random.Random(seed)
        weights={p:rng.random() for p in product(range(8),repeat=3)}
        def decide(c,h,v):
            score=weights[tuple(int(x-h/2) for x in c)]
            if h>1 and (h>=4 or score<.35):
                return "split"
            return "skip" if score>.75 else "leaf"
        leaves,ratio=exercise(tree.build_balanced,decide,3)
        assert ratio<=2
        out.writerow(["holes"+str(seed),len(leaves),ratio])
    analytic(out)

if __name__=="__main__":
    main()
