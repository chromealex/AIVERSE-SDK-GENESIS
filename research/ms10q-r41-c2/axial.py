"""Synthetic C6 → C7 → C2 → C1 → C19, no accepted reference inputs."""
import hashlib
import math
from morphospace.r4 import field, union, tree, extract, lattice, config, refine, frozen


def primitive(a,b,r=.064):
    return field.prepare(dict(parts=[dict(id="p", parent=None,points=[list(a),list(b)],
                                         radii=[[r,r]]*2)]))


def fail(reason,fn,*args,**kw):
    try:
        fn(*args,**kw)
    except ValueError as exc:
        assert reason in str(exc),str(exc)
        return
    raise AssertionError("missing refusal")


def build(rows, module, depth=9, **kw):
    cfg=dict(config(rows),depth=depth,origin=(-.5,)*3,step=2.**-depth,**kw)
    stats={}
    value=lattice(cfg,union.prepare(rows),stats)
    leaves=tree.build(cfg,value,module.prepare(rows,cfg))
    return leaves,cfg,value,stats


def measure(rows,module):
    leaves,cfg,value,stats=build(rows,module)
    negative=mixed=0
    for i,j,k,h in leaves:
        n=sum(value(i+x,j+y,k+z)<0 for x in (0,h) for y in (0,h) for z in (0,h))
        negative+=n>0
        mixed+=0<n<8
    try:
        mesh=extract.extract(leaves,cfg,value)
    except ValueError as exc:
        result=str(exc)
    else:
        z=[p[2] for p in mesh["positions"]]
        result=(len(mesh["indices"])//3,min(z),max(z))
    print(module.__name__,len(leaves),negative,mixed,stats["samples"],result,flush=True)
    return leaves,negative,mixed,result


def main():
    low,high=1/4096,63/4096
    a,b=(0.,0.,low),(0.,0.,high)
    rows=primitive(a,b)
    f=refine.prepare(rows,config(rows))
    outside=(1.,)*8
    mid=(0,0,(low+high)/2)
    for signs in (outside,(0.,)*8,(-1.,)*8,(-1.,)*4+(1.,)*4):
        assert f(mid,1/64,signs)=="split"
    for end in (low,high):
        assert f((0,0,end),1/64,outside)=="split"
    assert f((0,0,-.04),1/64,outside)=="leaf"
    h=(high-low)/4
    assert f(mid,h,(-1.,)*8)=="leaf"
    assert f(mid,math.nextafter(h,1),outside)=="split"
    fail("midpoint",f,mid,h,outside)
    fail("midpoint",f,mid,h,(0.,)*8)
    fail("axial",refine.prepare,[dict(rows[0],_data=())],config(rows))
    fail("depth",build,rows,refine,8)
    fail("max_nodes",build,rows,refine,9,max_nodes=1)
    # Exact flat ends, immediately inside and outside, both orientations.
    for endpoints in ((a,b),(b,a)):
        proxy=union.prepare(primitive(*endpoints))
        for end,interior,exterior in ((low,high,-1.),(high,low,1.)):
            assert proxy((0,0,end))[0]==0
            assert proxy((0,0,math.nextafter(end,interior)))[0]<0
            assert proxy((0,0,math.nextafter(end,exterior)))[0]>0
    old=measure(rows,frozen)
    assert old[1:3]==(0,0) and isinstance(old[3],str)
    new=measure(rows,refine)
    assert new[1] and new[2]
    assert isinstance(new[3],tuple)
    assert max(abs(new[3][1]-low),abs(new[3][2]-high))<=2.**-9
    assert new[0]==build(rows,refine)[0]==build(primitive(b,a),refine)[0]
    long=primitive((0,0,-.125),(0,0,.125))
    assert build(long,refine)[0]==build(long,frozen)[0]
    tilted=primitive((0,0,low),(.004,.003,high))
    leaves,cfg,value,_=build(tilted,refine)
    assert any(value(*q[:3])<0 for q in leaves)
    # C23's extreme aspect ratio control with the actual fixed budgets.
    tiny=primitive((0.,0.,.007),(0.,0.,.009),.125)
    cfg=config(tiny)
    f=refine.prepare(tiny,cfg)
    assert f((.015625,)*3,.03125,outside)=="split"
    stats={}
    value=lattice(cfg,union.prepare(tiny),stats)
    try:
        result=tree.build(cfg,value,f)
    except ValueError as exc:
        assert str(exc) in ("R4 max_nodes exceeded","R4 max_leaves exceeded","sample budget")
        print("extreme refused",str(exc),stats["samples"])
    else:
        assert any(value(*q[:3])<0 for q in result)
        print("extreme leaves",len(result),stats["samples"])
    print("tilted",len(leaves),"short traversal",hashlib.sha256(repr(new[0]).encode()).hexdigest())


if __name__=="__main__":
    main()
