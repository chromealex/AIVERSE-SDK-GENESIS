"""Audit the rendered collection and exercise both gravity extremes on every mesh."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"examples"))
from bake import bake, require, unpack, vectors
from collection import recipe_for
from fetch import CATALOG, source
from gallery import inspect


def audit(bridge,cache,folder):
    require(Counter(item["group"] for item in CATALOG.values())==
            {"plants":10,"animals":10,"people":10},"Expected three groups of ten")
    meshes=set()
    images=set()
    for key,item in CATALOG.items():
        dest=folder/key
        size,digest=inspect(dest,item["lineage"],1000,calibrate=key==item["lineage"])
        report=json.loads((dest/"result.json").read_text())
        images.add(report["pngSha256"])
        data=source(key,cache)
        require(hashlib.sha256(data).hexdigest()==digest,"Source mismatch")
        doc,buf=unpack(data)
        h=hashlib.sha256()
        for prim in doc["meshes"][0]["primitives"]:
            h.update(vectors(doc,buf,prim["attributes"]["POSITION"]).tobytes())
        meshes.add(h.digest())
        heights=[]
        for g in (500,1000,2000):
            recipe=recipe_for(bridge,key,{"gravityMilliG":g},data)
            baked,bounds=bake(data,recipe)
            heights.append(bounds[1])
            if g==1000:
                require(recipe==report["recipe"] and hashlib.sha256(baked).hexdigest()==report["glbSha256"],
                        "Earth replay mismatch")
            doc,buf=unpack(baked)
            require(all(mat["pbrMetallicRoughness"]["metallicFactor"]==0 for mat in doc["materials"]),
                    "Expected nonmetal surfaces")
            for prim in doc["meshes"][0]["primitives"]:
                n=vectors(doc,buf,prim["attributes"]["NORMAL"])
                require(np.max(np.abs(np.linalg.norm(n,axis=1)-1))<.001,"Normal transform")
        require(heights[0]>heights[1]>heights[2],"Unexpected response to gravity")
    require(len(meshes)==len(images)==30,"Duplicate geometry or frame")
    print("30 distinct source meshes, 30 verified frames, 90 mesh bakes")


if __name__=="__main__":
    audit(*(Path(x) for x in sys.argv[1:]))
