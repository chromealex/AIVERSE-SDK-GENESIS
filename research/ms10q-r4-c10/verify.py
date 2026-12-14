"""Synthetic analytical fixture only. Never load a reference or render."""
import copy
import json
import struct
import subprocess
import sys
import types

sys.path[:0] = [".","tests"]
import audit
from morphospace import covers, glb, mesh, q1, traits
from morphospace_geometry import require

r4 = types.ModuleType("morphospace.r4")
r4.__path__ = []
sys.modules[r4.__name__] = r4
for name, sha in (
    ("attribution","1a30c1c5e6715ed628a2d2ef6daa843130738243"),
    ("uv","029f91d2acc03f94ab2bb0b4d72d0ecf9c28eb19"),
    ("materials","465e66387ea32b19ec4be678d00c90236fd41298"),
):
    mod = types.ModuleType("morphospace.r4."+name)
    mod.__package__ = "morphospace.r4"
    sys.modules[mod.__name__] = mod
    setattr(r4,name,mod)
    path = "morphospace/r4/"+name+".py"
    exec(compile(subprocess.check_output(["git","show",sha+":"+path]),path,"exec"),mod.__dict__)


def distance(p, point):
    return p["sign"]*point[2]


def external(data):
    doc, _ = audit.decode(data)
    doc["images"][0]["uri"] = "invalid"
    raw = json.dumps(doc).encode()
    raw += b" "*(-len(raw)%4)
    tail = data[20+struct.unpack_from("<I",data,12)[0]:]
    return struct.pack("<4sIII4s",b"glTF",2,20+len(raw)+len(tail),len(raw),b"JSON")+raw+tail


def test(seed, role):
    vector = traits.validate(dict(version="morphospace/1",plant=0,cover="cloth"))
    plan = dict(parts=[dict(id=k,parent=p,role=r,cover="cloth",color=c,
                            points=[[0,0,0],[0,0,z]])
                       for k,p,r,c,z in (("x",None,"body",[.1,.2,.3,1],1),
                                          ("y","x",role,[.3,.4,.5,1],-1))])
    primitives = [dict(owner="x",sign=-1),dict(owner="y",sign=1)]
    raw = dict(positions=[(1,0,0),(0,1,0),(-1,0,0),(0,-1,0),(0,0,1),(0,0,-1)],
               indices=[v for i in range(4) for v in (i,(i+1)%4,4,(i+1)%4,i,5)])
    def sample(pt):
        return (-abs(pt[2]), "x" if pt[2]>=0 else "y")
    assigned = r4.attribution.assign(plan,raw,sample)
    surface = r4.uv.build(plan,mesh.finish(plan,assigned))
    n = len(surface["positions"])
    skin = dict(joints=[[0]*4]*n,weights=[[1,0,0,0]]*n,
                bones=[dict(parent=-1,translation=[0]*3,
                            inverseBind=[int(i%5==0) for i in range(16)])])
    fields = covers.resolve(vector,plan)
    specs = r4.materials.build(plan,surface,fields,seed)
    data = glb.export(surface,skin,specs)
    bound = q1.bind(data,plan,surface,specs)
    args = [data,bound,vector,seed,plan,raw,surface,primitives,distance]
    result = audit.validate(*args)
    require(result["faces"]==8 and result["copies"]>0, "missing controls")
    require(data == glb.export(surface,skin,specs), "replay")
    def reject(values, reason):
        try:
            audit.validate(*values)
        except ValueError as exc:
            if reason not in str(exc):
                raise
            return
        raise AssertionError("corruption accepted")
    blob = external(data)
    reject([blob,q1.bind(blob,plan,surface,specs),*args[2:]],"external")
    reject([*args[:3],seed^1,*args[4:]],"cover assignment")
    reject([*args[:2],dict(vector,cover="fur"),*args[3:]],"cover differs")
    reject([*args[:-1],lambda p,x:-distance(p,x)],"field attribution")
    reject([*args[:-2],primitives[::-1],distance],"primitive roster")
    damaged = copy.deepcopy(surface)
    damaged["colors"][0] = [0,0,0,1]
    blob = glb.export(damaged,skin,specs)
    reject([blob,q1.bind(blob,plan,damaged,specs),*args[2:6],damaged,*args[7:]],"vertex drift")
    # Same-profile relabeling survives table checks, not the field witness.
    if role == "limb":
        fake = copy.deepcopy(surface)
        fake["faceParts"] = fake["face_parts"] = ["y" if k=="x" else "x" for k in surface["faceParts"]]
        reject([data,q1.bind(data,plan,fake,specs),*args[2:6],fake,*args[7:]],"field attribution")
    return 6+int(role=="limb")


if __name__=="__main__":
    print("synthetic 4 controls, negative",sum(test(s,r) for s in (42,43) for r in ("limb","sensor")))
