"""Audit the fixed-camera growth series and replay it in both plugin modes."""
from pathlib import Path
import hashlib
import json
import sys
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"examples"))
from bake import unpack, require, vectors
from grow import develop
from gallery import inspect


def verify_mesh(blob,recipe):
    doc,data=unpack(blob)
    require(len(doc["images"])==6 and len(doc["meshes"])==1,"Unexpected resources")
    parts=doc["meshes"][0]["primitives"]
    require(len(parts)==2,"Expected wood and leaves")
    for p in parts:
        pos=vectors(doc,data,p["attributes"]["POSITION"])
        acc=doc["accessors"][p["indices"]]
        view=doc["bufferViews"][acc["bufferView"]]
        require(acc["componentType"]==5125 and acc["count"]%3==0,"Invalid index format")
        tri=np.frombuffer(data,"<u4",count=acc["count"],offset=view["byteOffset"]).reshape(-1,3)
        require(tri.max()<len(pos),"Index out of range")
        a,b,c=pos[tri].transpose(1,0,2)
        require(np.all(np.linalg.norm(np.cross(b-a,c-a),axis=1)>0),"Degenerate triangle")
    growth=recipe["growth"]
    expected=growth["branchCount"]*6*4*growth["shootsPerTwig"]*9
    require(len(pos)==expected*11,"Leaf count mismatch")
    return expected


def main(native,cache,folder):
    series=[]
    scenes=[]
    for orbit in (800,1000,1400):
        dest=folder/f"tree-{orbit}"
        size,_=inspect(dest,"tree",1000,calibrate=False)
        scenes.append((dest/"scene.json").read_bytes())
        report=json.loads((dest/"result.json").read_bytes())
        planet={"orbitMilliAU":orbit}
        for mode in (0,1):
            bridge=native/f"specimens{mode}"
            blob,bounds,recipe=develop(bridge,planet,17,cache)
            leaves=verify_mesh(blob,recipe)
            if mode==0:
                require(recipe==report["recipe"] and
                        hashlib.sha256(blob).hexdigest()==report["glbSha256"],"Replay failed")
                series.append([size[1],recipe["growth"]["branchCount"],leaves])
            else:
                require(np.max(np.abs(size-bounds))<.002,"Numeric mode tolerance exceeded")
            again,_,_=develop(bridge,planet,17,cache)
            require(blob==again,"Same-mode replay changed")
    require(len(set(scenes))==1,"Camera or lighting changed")
    require(np.all(np.diff(series,axis=0)<0),"Missing growth response")
    changed,_,different=develop(native/"specimens0",planet,29,cache)
    require(different["growth"]==report["recipe"]["growth"],"Seed affected selection")
    def trunk(model):
        doc,data=unpack(model)
        return vectors(doc,data,doc["meshes"][0]["primitives"][0]["attributes"]["POSITION"])
    require(not np.array_equal(trunk(changed),trunk(blob)),"No seed variation")
    print("Fixed camera, two modes and repeatability OK",series)


if __name__=="__main__":
    main(*(Path(x) for x in sys.argv[1:]))
