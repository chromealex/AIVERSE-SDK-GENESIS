"""Check the nine real, textured GLB + PNG pairs produced by examples/bake.py."""
import hashlib
import json
from pathlib import Path
import struct
import sys
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"examples"))
from bake import unpack, vectors, require


def inspect(folder, line, g, calibrate=True):
    meta=json.loads((folder/"result.json").read_text())
    scene=json.loads((folder/"scene.json").read_text())
    require(scene["model"]=="specimen.glb","Unexpected scene asset")
    payload=(folder/"specimen.glb").read_bytes()
    frame=(folder/"specimen.png").read_bytes()
    for ext,raw in (("glb",payload),("png",frame)):
        require(hashlib.sha256(raw).hexdigest()==meta[ext+"Sha256"],"Hash mismatch")
    require(frame.startswith(b"\x89PNG\r\n\x1a\n") and struct.unpack_from(">II",frame,16)==(2048,2048),
            "Wrong frame dimensions")
    doc,binary=unpack(payload)
    recipe=doc["asset"]["extras"]["genesis"]
    require(recipe==meta["recipe"] and recipe["lineage"]==line and recipe["generation"]==192
            and recipe["input"].get("gravityMilliG",1000)==g,"Wrong recipe")
    points=[]
    for primitive in doc["meshes"][0]["primitives"]:
        attributes=primitive["attributes"]
        v=vectors(doc,binary,attributes["POSITION"])
        n=vectors(doc,binary,attributes["NORMAL"])
        require(np.max(np.abs(np.linalg.norm(n,axis=1)-1))<.001,"Invalid normal")
        points.append(v)
    xyz=np.concatenate(points)
    size=np.ptp(xyz,axis=0)
    require(np.max(abs(size-meta["sizeMetres"]))<.0001 and abs(xyz[:,1].min())<.0001,
            "Bounds or ground mismatch")
    if g==1000 and calibrate:
        if line=="human":
            require(abs(size[1]-68.9*.0254)<.05,"Human stature outside calibration")
        elif line=="deer":
            # Pinned stag faces +Z. This slice crosses the back just before the neck.
            shoulder=xyz[(abs(xyz[:,0])<.08)&(xyz[:,2]>.07)&(xyz[:,2]<.13),1].max()
            print("Approximate withers (m)",shoulder)
            require(.90<=shoulder<=1.05 and 1.34<=size[2]<=2.06,"Deer calibration")
        else:
            require(abs(size[1]/4.55674-1)<.06,"Tree deviates from reference asset")
    print(folder.name, np.round(size,3))
    return size, None if recipe["schema"]==3 else recipe["sourceSha256"]


def main(root):
    for line in ("tree","deer","human"):
        results=[inspect(root/f"{line}-{g}",line,g) for g in (500,1000,2000)]
        require(len({digest for _,digest in results})==1,"Changed source")
        low,earth,high=(size for size,_ in results)
        require(low[1]>earth[1]>high[1] and low[1]/low[0]>earth[1]/earth[0]>high[1]/high[0],
                "Missing gravity response")


if __name__=="__main__":
    main(Path(sys.argv[1]))
