"""Synthetic C19 extractor to GLB, before any real R4 trials."""
from copy import deepcopy
from hashlib import sha256
from itertools import product
from math import hypot
import subprocess
import sys
import types

from morphospace import mesh, q1, glb, textures
from morphospace.r4 import uv
import morphospace_geometry as geometry
import morphospace_materials as c10


def module(name, pin):
    path="morphospace/r4/"+name+".py"
    code=subprocess.check_output(["git","show",pin+":"+path])
    obj=types.ModuleType("morphospace.r4."+name)
    obj.__package__="morphospace.r4"
    sys.modules[obj.__name__]=obj
    exec(compile(code,path,"exec"),obj.__dict__)
    setattr(sys.modules['morphospace.r4'],name,obj)
    return obj


def reject(fn,*args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("missed refusal")


def analytic():
    # Coarse negative X, refined positive X. No endpoint or candidate field.
    leaves=[]
    for x,y,z in product(range(0,16,2),repeat=3):
        if x<8:
            leaves.append((x,y,z,2))
        else:
            leaves.extend((x+i,y+j,z+k,1) for i,j,k in product(range(2),repeat=3))
    cfg=dict(origin=(-1.,)*3,step=.125,depth=4,max_leaves=250000,max_triangles=900000)
    def value(x,y,z):
        return hypot(x-8,y-8,z-8)*.125-.69
    return extractor.extract(leaves,cfg,value)


def octa():
    ids=[]
    for i in range(4):
        j=(i+1)%4
        ids.extend((i,j,4,j,i,5))
    return dict(positions=[[1,0,0],[0,1,0],[-1,0,0],[0,-1,0],[0,0,1],[0,0,-1]],indices=ids)


def prepare(raw):
    base=dict(id="a0",parent=None,role="body",cover="skin",color=[1.]*4,
              points=[[0.,0.,-.7],[0.,0.,0.]],radii=[[.4,.4]]*2)
    tip=dict(base,id="a1",parent="a0",points=[[0.,0.,0.],[0.,0.,.7]])
    plan=dict(parts=[base,tip])
    p=raw["positions"]
    ids=raw["indices"]
    owners=[]
    rim={}
    for i in range(0,len(ids),3):
        tri=ids[i:i+3]
        upper=sum(p[j][2] for j in tri)>0
        owners.append("a1" if upper else "a0")
        if upper:
            for j,b in enumerate(tri):
                a=tri[j-1]
                if (b,a) in rim:
                    del rim[b,a]
                else:
                    rim[a,b]=True
    follow=dict(rim.keys())
    assert len(follow)==len(rim)
    loop=[min(follow)]
    while loop[-1] in follow:
        loop.append(follow.pop(loop[-1]))
    assert not follow and loop.pop()==loop[0]
    surface=mesh.finish(plan,dict(raw,colors=[[1.]*4 for _ in p],face_parts=owners,
                        attachments=[dict(child="a1",parent="a0",boundary=loop)]))
    def sample(p):
        return hypot(*p)-.69, "a1" if p[2]>0 else "a0"
    assigned=mesh.finish(plan,attribution.assign(plan,raw,sample))
    assert assigned["faceParts"]==surface["faceParts"]
    return plan,assigned


def signature(s):
    return sorted((tuple(s["positions"][i]),s["uvs"][i],s["tangents"][i]) for i in s["indices"])


def exercise(raw):
    plan,w=prepare(raw)
    before=deepcopy(w)
    s=uv.build(plan,w)
    assert w==before
    k=binder.build(plan,s)
    copies=uv.check_skin(s,k)
    assert copies>0 and s["joins"]==w["joins"]
    assert [s["source_indices"][i] for i in s["indices"]]==w["indices"]
    n=len(w["positions"])
    alt=deepcopy(w)
    for name in ("positions","normals","colors","faceParts","face_parts"):
        alt[name]=alt[name][::-1]
    loop=alt["joins"][0]["loop"]
    alt["joins"][0]["loop"]=[n-1-i for i in loop]
    alt["indices"]=[n-1-i for j in range(len(w["indices"])-3,-1,-3)
                    for i in (w["indices"][j+1],w["indices"][j+2],w["indices"][j])]
    assert signature(uv.build(plan,alt))==signature(s)
    for name in ("joints","weights","source_indices","normals"):
        a,b=deepcopy(s),deepcopy(k)
        if name in b:
            b[name][-1]=list(b[name][-1])
            b[name][-1][0]+=1
        elif name=="normals":
            a[name][-1]=[0.,0.,0.]
        else:
            a[name][-1]=-1
        reject(uv.check_skin,a,b)
    for kind in ("missing","duplicate","normal","loop"):
        bad=deepcopy(w)
        if kind=="missing":
            del bad["indices"][:3]
            del bad["faceParts"][:1]
        elif kind=="duplicate":
            bad["indices"].extend(bad["indices"][:3])
            bad["faceParts"].append(bad["faceParts"][0])
        elif kind=="normal":
            bad["normals"][0]=[-x for x in bad["normals"][0]]
        else:
            bad["joins"][0]["loop"].reverse()
        reject(uv.build,plan,bad)
    fields={x["id"]:dict(role=x["role"],cover=x["cover"]) for x in plan["parts"]}
    for seed in (42,43):
        def export():
            split=uv.build(plan,w)
            skin=binder.build(plan,split)
            mat=pbr.build(plan,split,fields,seed)
            blob=glb.export(split,skin,mat)
            return blob,q1.bind(blob,plan,split,mat)
        data,meta=export()
        assert (data,meta)==export()
        g=geometry.validate(data)
        c10.validate(data,plan,meta,expected=c10.expectations(plan,seed,textures.build))
        print(seed,n,g["triangles"],copies,len(loop),sha256(data).hexdigest(),flush=True)


if __name__=="__main__":
    assert __debug__
    extractor=module("extract","4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5")
    pbr=module("materials","465e66387ea32b19ec4be678d00c90236fd41298")
    attribution=module("attribution","1a30c1c5e6715ed628a2d2ef6daa843130738243")
    binder=module("rig","2e5353238c66167beda14b4dd94b01648e49f2dd")
    exercise(octa())
    exercise(analytic())
