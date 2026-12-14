"""R4.1 synthetic diagnostic in metres. Only grid phase differs from config."""
from hashlib import sha256
import json
from pathlib import Path
import sys

from morphospace import q1, r4
from morphospace.r4 import tree, refine, field, extract, union
from check import check, compare, hits, need


def cases():
    for name,length,radius in (("wide",.012,.008),("short",.00025,.008),
                               ("thin",.012,.0015),("ridge",.012,.008)):
        for c,s in ((1.,0.),(.8,.6)):
            for phase in (0.,.25,.5):
                yield name,length,radius,c,s,phase


def attempt(case):
    name,length,radius,c,s,phase = case
    half = length/2
    stations = [(-half,radius),(half,radius)]
    if name=="ridge":
        stations = [(-half,.004),(-.000125,.004),(0.,radius),(.000125,.004),(half,.004)]
    p = dict(id="p", parent=None, points=[[-s*y,c*y,0.] for y,_ in stations],
             radii=[[r,r] for _,r in stations], up=[c,s,0.], role="stem",
             cover="smooth",color=[.25,.5,.75,1.],sharpEdges=[])
    plan = dict(parts=[p])
    before = q1.digest(plan)
    row = dict(profile=name,sin=s,phase=phase,stage="field")
    origin = (0.,0.,0.)
    try:
        q1.preflight(plan)
        prims = field.prepare(plan)
        sample = union.prepare(prims)
        need(sample(origin)[0]<0,"centre outside")
        cfg = r4.config(prims)
        if phase:
            x,y,z = cfg["origin"]
            cfg["origin"] = x,y+phase*cfg["step"]*(1<<cfg["depth"])/32,z
        layers = set()
        lattice = r4.lattice(cfg,sample,row)

        def value(i,j,k):
            d = lattice(i,j,k)
            if d<0:
                layers.add(j)
            return d

        row["stage"] = "tree"
        leaves = tree.build(cfg,value,refine.prepare(prims,cfg))
        row["leaves"] = len(leaves)
        row["min_step"] = min(cell[3] for cell in leaves)*cfg["step"]
        row["stage"] = "extract"
        surf = extract.extract(leaves,cfg,value)
        row["digest"] = sha256(json.dumps(surf,allow_nan=False).encode()).hexdigest()
        row["stage"] = "sections"
        pts = [(c*x+s*y,-s*x+c*y,z) for x,y,z in surf["positions"]]
        idx = surf["indices"]
        tris = [idx[i:i+3] for i in range(0,len(idx),3)]
        probes = [(origin,i,[(-r,r),(r,r)]) for i,r in enumerate((radius,half,radius))]
        sections = [hits(pts,tris,origin,i) for i in range(3)]
        row["widths"] = [q[1]-q[0] if len(q)==2 else None for q in sections]
        row["counts"] = list(map(len,sections))
        try:
            result = check(dict(positions=pts,indices=idx),probes,1)
        except ValueError as exc:
            if str(exc) in ("section error","lost section or fused gap"):
                row["connected"] = True  # incidence was already checked
            raise
        row["connected"] = True
        row["error"] = result["worst"]
        row["stage"] = "pass"
    except ValueError as exc:
        row["reason"] = str(exc)
    if not s and "samples" in row:
        row["layers"] = len(layers)
    need(before==q1.digest(plan),"mutation")
    print(name,s,phase,row["stage"],row.get("reason",""),flush=True)
    return row


def negative():
    v = [(0,0,0),(1,0,0),(0,1,0),(0,0,1)]
    f = [0,1,2,0,3,1,0,2,3,1,3,2]
    probes = [((0,.25,.25),0,[(0,1),(.5,1)])]
    check(dict(positions=v,indices=f),probes,1)
    for reason,fn,args in [
        ("lost section",compare,([0],probes[0][2])),
        ("section error",compare,([0,.7],probes[0][2])),
        ("open edge",check,(dict(positions=v,indices=f[:-3]),probes,1)),
        ("component mismatch",check,(dict(positions=v+[(x,y+2,z) for x,y,z in v],
                                          indices=f+[i+4 for i in f]),probes,1))]:
        try:
            fn(*args)
        except ValueError as exc:
            need(str(exc).startswith(reason),"wrong rejection")
        else:
            raise AssertionError(reason)


if __name__=="__main__":
    negative()
    rows = [attempt(case) for case in cases()]
    Path(sys.argv[1]).write_text(json.dumps(rows,sort_keys=True,allow_nan=False)+"\n")
    sys.exit(int(any(row["stage"]!="pass" for row in rows)))
