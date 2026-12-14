"""Q1/1 assembly. All model inputs originate in one native snapshot."""
import hashlib
import json
import math


def require(ok, message):
    if not ok:
        raise ValueError(message)


def preflight(plan):
    parts=plan["parts"]
    require(parts,"empty plan")
    points=[]
    diameter=0.
    seen={None}
    for p in parts:
        require(p["id"] not in seen and p["parent"] in seen,"hierarchy")
        seen.add(p["id"])
        require(len(p["points"])==len(p["radii"])>=2,"station count")
        for point,r in zip(p["points"],p["radii"]):
            require(len(point)==3 and len(r)==2 and
                    all(math.isfinite(x) for x in (*point,*r)),"invalid station")
            points.append(point)
            diameter=max(diameter,2*max(r))
    D=max(diameter,*(max(c)-min(c) for c in zip(*points)))
    require(math.isfinite(D),"nonfinite span")
    limit=max(.00002,.00002*D)
    for p in parts:
        for i,r in enumerate(p["radii"]):
            thickness=2*min(r)
            require(thickness>=limit,
                    f'thickness part={p["id"]} station={i} measured={thickness} limit={limit}')
    return D


def digest(plan):
    return hashlib.sha256(json.dumps(plan,sort_keys=True,separators=(",",":"),
                                     allow_nan=False).encode()).hexdigest()


def bind(data,body,surface,pbr):
    labels=surface["faceParts"]
    materials=pbr["faceMaterials"]
    require(len(labels)==len(materials)>0 and 3*len(labels)==len(surface["indices"]),"face count")
    require(set(labels)=={p["id"] for p in body["parts"]},"part coverage")
    require(not surface["sharpEdges"],"undeclared sharpness")
    require(all(type(i) is int and 0<=i<len(pbr["materials"]) for i in materials),"material index")
    order=sorted(range(len(labels)),key=materials.__getitem__)
    return dict(schema="ms10q/1",sha256=hashlib.sha256(data).hexdigest(),
                planSha256=digest(body),faceParts=[labels[i] for i in order],
                joins=surface["joins"],sharpEdges=[],faceMaterials=[materials[i] for i in order])


def export_q1(snap):
    from . import plan
    v,seed=snap["vector"],snap["seed"]
    body=plan(v,seed)
    return export_active(v,seed,body)


def export_active(v,seed,body,*,slots=None):
    preflight(body)
    original=digest(body)
    from . import covers,mesh,uv,rig,materials as pbr,glb
    fields=covers.resolve(v,body)
    if len(body["parts"])>1:
        from . import junctions
        require(callable(getattr(junctions,"stitch",None)),"C7 stitch unavailable")
    surface=mesh.build(body,slots=slots)
    surface=uv.build(body,surface)
    skin=rig.build(body,surface)
    materials=pbr.build(body,surface,fields,seed)
    data=glb.export(surface,skin,materials)
    require(digest(body)==original,"plan changed")
    return data,bind(data,body,surface,materials)


def generate_q1(vector,seed,mode=0):
    from . import snapshot
    return export_q1(snapshot(vector,seed,mode))
