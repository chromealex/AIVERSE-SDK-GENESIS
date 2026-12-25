"""Check the packed geometry, inverse binds, walk loop and reproducible sample captures."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"examples"))
from bake import unpack
from fauna import WORLDS, develop


def inspect(blob,recipe,size):
    doc,data=unpack(blob)
    assert doc["asset"]["extras"]["genesis"]==recipe

    def read(index):
        a=doc["accessors"][index]
        view=doc["bufferViews"][a["bufferView"]]
        dtype={5123:"<u2",5125:"<u4",5126:"<f4"}[a["componentType"]]
        raw=np.frombuffer(data,dtype=dtype,offset=view["byteOffset"],
                          count=view["byteLength"]//np.dtype(dtype).itemsize)
        assert np.isfinite(raw).all()
        return raw.reshape(a["count"],-1)

    rig=doc["skins"][0]
    inverse=read(rig["inverseBindMatrices"]).reshape(-1,4,4).transpose(0,2,1)
    parents={child:i for i,node in enumerate(doc["nodes"]) for child in node.get("children",[])}
    world={}
    for i,node in enumerate(rig["joints"]):
        matrix=np.eye(4)
        matrix[:3,3]=doc["nodes"][node]["translation"]
        world[node]=world[parents[node]]@matrix if node in parents else matrix
        assert np.allclose(world[node]@inverse[i],np.eye(4),atol=2e-6)
    assert len(world)==27
    points=[]
    for primitive in doc["meshes"][0]["primitives"]:
        fields={k:read(i) for k,i in primitive["attributes"].items()}
        p=fields["POSITION"]
        points.append(p)
        assert all(len(value)==len(p) for value in fields.values())
        assert np.allclose(np.linalg.norm(fields["NORMAL"],axis=1),1)
        if "TANGENT" in fields:
            t=fields["TANGENT"]
            assert np.allclose((fields["NORMAL"]*t[:,:3]).sum(axis=1),0,atol=1e-5)
            assert np.allclose(np.linalg.norm(t[:,:3],axis=1),1) and (abs(t[:,3])==1).all()
        assert fields["JOINTS_0"].max()<len(world)
        assert (fields["WEIGHTS_0"]>=0).all() and np.allclose(fields["WEIGHTS_0"].sum(axis=1),1)
        tri=read(primitive["indices"]).reshape(-1,3)
        assert tri.max()<len(p)
        a,b,c=p[tri.T]
        assert (np.linalg.norm(np.cross(b-a,c-a),axis=1)>0).all()
    points=np.concatenate(points)
    assert np.allclose(np.ptp(points,axis=0),size) and abs(points[:,1].min())<1e-6
    walk=doc["animations"][0]
    assert walk["name"]=="Walk" and len(walk["channels"])==20
    for channel in walk["channels"]:
        assert channel["target"]["node"] in world and channel["target"]["path"]=="rotation"
        s=walk["samplers"][channel["sampler"]]
        t=read(s["input"])[:,0]
        q=read(s["output"])
        assert len(t)==len(q)==97 and t[0]==0 and (np.diff(t)>0).all()
        assert np.allclose(np.linalg.norm(q,axis=1),1) and np.allclose(q[0],q[-1],atol=1e-6)
    return hashlib.sha256(points.tobytes()).digest()


def main(native,captures):
    bridge=native/"specimens0"
    try:
        develop(bridge,{"preset":"locked"})
    except ValueError as exc:
        assert "--last-survivor" in str(exc)
    else:
        raise AssertionError("Extinct population exported without consent")
    meshes=set()
    for key in WORLDS:
        blob,size,recipe=develop(bridge,{"preset":key},allow_history=True)
        meshes.add(inspect(blob,recipe,size))
        folder=captures/key
        report=json.loads((folder/"result.json").read_text())
        assert json.loads(json.dumps(recipe))==report["recipe"]
        assert size==report["sizeMetres"] and blob==(folder/"specimen.glb").read_bytes()
        for ext in ("glb","png"):
            assert hashlib.sha256((folder/("specimen."+ext)).read_bytes()).hexdigest()==report[ext+"Sha256"]
        direct={"preset":key,"generations":recipe["generation"]}
        snapshot=json.loads(subprocess.check_output([bridge,json.dumps(direct),"--fauna"]))
        assert snapshot["status"]=="living" and snapshot["habitat"]==recipe["habitat"]
        assert snapshot["anatomy"]==recipe["anatomy"]
        print(key,recipe["generation"],"OK",flush=True)
    assert len(meshes)==6
    blob,size,recipe=develop(bridge,{"preset":"earth"},seed=9)
    assert inspect(blob,recipe,size) in meshes and blob!=(captures/"earth"/"specimen.glb").read_bytes()


if __name__=="__main__":
    main(*map(Path,sys.argv[1:]))
