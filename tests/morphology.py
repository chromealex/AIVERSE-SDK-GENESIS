"""Audit ECS-driven tree geometry. Optionally compare the six rendered captures."""
import hashlib
import json
from pathlib import Path
import struct
import sys

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"examples"))
from bake import unpack, require, vectors
from biosphere import develop, form_for

PRESETS=("earth","superEarth","ocean","redStar","locked","alteredAir")


def check_geometry(blob,bounds,recipe):
    doc,data=unpack(blob)
    require(doc["asset"]["extras"]["genesis"]==recipe,"Recipe mismatch")
    require(len(doc["images"])==6 and len(doc["materials"])==2,"Missing maps")
    parts=doc["meshes"][0]["primitives"]
    require(len(parts)==2,"Wood and leaf geometry required")
    points=[]
    for part in parts:
        attrs=part["attributes"]
        xyz=vectors(doc,data,attrs["POSITION"])
        n=vectors(doc,data,attrs["NORMAL"])
        require(np.max(np.abs(np.linalg.norm(n,axis=1)-1))<.001,"Invalid normal")
        acc=doc["accessors"][part["indices"]]
        view=doc["bufferViews"][acc["bufferView"]]
        require(acc["componentType"]==5125 and acc["count"]%3==0,"Invalid triangle layout")
        ids=np.frombuffer(data,"<u4",count=acc["count"],offset=view["byteOffset"]).reshape(-1,3)
        require(ids.max()<len(xyz),"Out-of-bounds index")
        a,b,c=xyz[ids].transpose(1,0,2)
        require(np.all(np.linalg.norm(np.cross(b-a,c-a),axis=1)>0),"Degenerate triangle")
        points.append(xyz)
    wood,leaves=points
    g=recipe["growth"]
    count=g["branchCount"]*6*4*g["shootsPerTwig"]*recipe["form"]["blades"]
    require(len(leaves)==11*count,"Blade count changed")
    position=np.concatenate(points)
    require(abs(position[:,1].min())<.0001 and np.max(np.abs(np.ptp(position,axis=0)-bounds))<.0001,
            "Bounds or ground mismatch")
    return hashlib.sha256(wood.tobytes()+leaves.tobytes()).hexdigest()


def check_capture(folder,blob,bounds,recipe):
    report=json.loads((folder/"result.json").read_text())
    require(report["recipe"]==recipe and report["sizeMetres"]==bounds,"Capture recipe differs")
    require((folder/"specimen.glb").read_bytes()==blob,"GLB replay differs")
    png=(folder/"specimen.png").read_bytes()
    require(png[:8]==b"\x89PNG\r\n\x1a\n" and struct.unpack_from(">II",png,16)==(2048,2048),
            "Wrong screenshot dimensions")
    for data,ext in ((blob,"glb"),(png,"png")):
        require(hashlib.sha256(data).hexdigest()==report[ext+"Sha256"],"Hash mismatch")
    return (folder/"scene.json").read_bytes()


def main(native,cache,folder=None):
    scenes=set()
    for mode in (0,1):
        bridge=native/f"specimens{mode}"
        digests=set()
        for key in PRESETS:
            request={"preset":key}
            blob,bounds,recipe=develop(bridge,request,17,cache)
            digest=check_geometry(blob,bounds,recipe)
            digests.add(digest)
            if folder and mode==0:
                scenes.add(check_capture(folder/key,blob,bounds,recipe))
            if key=="earth":
                state=recipe["biosphere"]
                require(form_for(state)==form_for(dict(state,preset="locked")),"Preset-dependent model")
                for name,value in (("gravityMilliG",2000),("photoShareMilli",100),
                                   ("waterMilli",200),("lightMilli",100)):
                    require(form_for(state)!=form_for(dict(state,**{name:value})),"No response to "+name)
                again,_,_=develop(bridge,request,17,cache)
                require(blob==again,"Same-mode replay differs")
                other,size,variant=develop(bridge,request,31,cache)
                require(recipe["biosphere"]==variant["biosphere"],"Seed affected selection")
                require(digest!=check_geometry(other,size,variant),"No variation in vertices")
            print(mode,key,np.round(bounds,3))
        require(len(digests)==len(PRESETS),"Two presets have identical geometry")
        try:
            develop(bridge,{"preset":"earth","rainMm":0},17,cache)
        except ValueError as exc:
            require("No surviving producers" in str(exc),"Unexpected failure")
        else:
            raise ValueError("Rendered a dead population as a living tree")
    if folder:
        require(len(scenes)==1,"Comparisons need identical camera settings")


if __name__=="__main__":
    main(*(Path(x) for x in sys.argv[1:]))
