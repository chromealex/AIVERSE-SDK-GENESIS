from audit import *
import math,types
import inputs
from inputs import m


def reject(fn,*args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("corruption accepted")


def config_check(c):
    need({k:c[k] for k in BUDGET}==BUDGET,"budget")


def synthetic(pin=API):
    # Execute only the coordinator's pure config and lattice on analytic data.
    module=types.ModuleType("morphospace.r4")
    module.__package__="morphospace.r4"
    exec(compile(blob(pin,"morphospace/r4/__init__.py"),"r4.py","exec"),module.__dict__)
    p=dict(owner="x",lo=(-1.,)*3,hi=(1.,)*3,radius=1.)
    c=module.config([p])
    config_check(c)
    n=1<<18
    need(c["origin"]==(-2.,)*3 and c["step"]==4/n,"lattice scale")
    for bad in ([],[dict(p,radius=0)],[dict(p,hi=(1,1,math.inf))]):
        reject(module.config,bad)
    stats={}
    value=module.lattice(c,lambda x:(math.hypot(*x)-1,"x"),stats)
    for i,w in ((0,1),(n//4,0),(n//2,-1),(n,1),(n//2,-1)):
        need(value(i,n//2,n//2)==w,"distance")
    need(stats["samples"]==4,"cache")
    for i in (-1,True,n+1):
        reject(value,i,1,1)
    for d in (0,-1,math.nan):
        reject(module.lattice(c,lambda p:(d,"x"),{}),0,1,1)
    short=module.lattice(dict(c,max_samples=1),lambda p:(1,"x"),{})
    short(1,1,1)
    reject(short,2,1,1)
    reject(config_check,dict(c,samples_per_radius=3))
    for D in (1.,8.):
        r=max(1e-5,1e-5*D)
        def plan(t):
            return dict(parts=[dict(id="a",parent=None,points=[[0,0,0],[D,0,0]],radii=[[t,t]]*2)])
        reject(m.preflight,plan(math.nextafter(r,0)))
        need(m.preflight(plan(r))==m.preflight(plan(math.nextafter(r,math.inf)))==D,"floor")


def archive_controls():
    src=lines(R+"references-0.jsonl")
    dst=index(lines(S+"reference-0.jsonl"),"index",14)
    reject(index,src[1:],"case",14)
    reject(index,src+src[:1],"case",14)
    for exported in (False,True):
        x=next(x for x in src if ("sha256" in x)==exported)
        y=dst[x["seed"],x["case"]]
        bind(x,y,"reference")
        reject(bind,x,dict(y,sha256="0"*64),"reference")
        if exported:
            reject(bind,dict(x,limit=x["limit"]+1),y,"reference")
            reject(bind,x,dict(y,mapping="0"*64),"reference")
            reject(bind,x,dict(y,boundary="missing",s1="pass"),"reference")
        else:
            reject(bind,x,dict(y,reason="substituted"),"reference")
    need(freeze(API)["status"]=="insufficient","early release")


if __name__=="__main__":
    synthetic()
    archive_controls()
    print("C23 analytic configuration, signed distance and cache controls passed")
    print("Budget, threshold, corrupt archive and missing freeze controls passed")
