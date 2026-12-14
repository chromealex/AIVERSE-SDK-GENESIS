"""Owner boundary tests on an analytic sphere, without reference inputs."""
import csv
from math import dist
import sys
from morphospace.r4 import tree, refine, extract, config, lattice
from check import reject

def sample(p):
    return dist(p,(0,0,0))-.5,"unit"

out=csv.writer(sys.stdout,lineterminator="\n")
out.writerow("support mode visited samples leaves sizes vertices triangles status".split())
for support in ("uniform","local"):
    ps=[dict(lo=(-.5,)*3,hi=(.5,)*3,radius=.5)]
    if support=="local":
        ps.append(dict(lo=(.25,-.2,-.2),hi=(.5,.2,.2),radius=.125))
    cfg=config(ps)
    for fn in (tree.build, tree.build_balanced):
        stats={}
        value=lattice(cfg,sample,stats)
        visit=[]
        decide=refine.prepare(ps,cfg)
        def counted(c,h,v):
            visit.append(h)
            return decide(c,h,v)
        cells=fn(cfg,value,counted)
        sizes=sorted({x[3] for x in cells})
        if support=="local":
            assert len(sizes)>1
        idx=tree.Index(cells,cfg["depth"])
        for c in cells:
            assert idx.locate(*c[:3])==c
            for i in range(3):
                for sign in (-1,1):
                    for other in idx.neighbors(c,i,sign):
                        assert c in idx.neighbors(other,i,-sign)
                        if fn==tree.build_balanced:
                            assert other[3]<=2*c[3]
        try:
            surface=extract.extract(cells,cfg,value)
        except ValueError as exc:
            status=str(exc)
            nv=nt=""
            if support=="uniform":
                raise
        else:
            assert extract.extract(cells[::-1],cfg,value)==surface
            nv=len(surface["positions"])
            faces=surface["indices"]
            nt=len(faces)//3
            # Closed oriented sphere, no repeated directed edges.
            edges=set()
            for a,b,c in zip(*[iter(faces)]*3):
                edges.update(((a,b),(b,c),(c,a)))
            assert len(edges)==3*nt and all((b,a) in edges for a,b in edges)
            assert nv-len(edges)//2+nt==2
            status="closed"
        out.writerow([support,fn.__name__,len(visit),stats["samples"],len(cells),
                      " ".join(map(str,sizes)),nv,nt,status])
        if support=="uniform":
            count=stats["samples"]
            for budget in (count,count-1):
                sampler=lattice(dict(cfg,max_samples=budget),sample,{})
                if budget==count:
                    assert fn(cfg,sampler,decide)==cells
                else:
                    reject("sample budget",fn,cfg,sampler,decide)
