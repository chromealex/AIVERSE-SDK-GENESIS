"""Fetch a pinned CC0 specimen into a user-selected build directory."""
from pathlib import Path
import argparse
import hashlib
import json
import urllib.request
from urllib.parse import urlparse
import numpy as np
from bake import pack, require, vectors


CATALOG = json.loads(Path(__file__).with_name("sources.json").read_text())


def read(item, cache=None):
    url = item["url"]
    require(urlparse(url).hostname in ("grab3d.com","dl.polyhaven.org"), "Unexpected host")
    if cache is not None:
        path = cache / item["sha256"]
        if path.is_file():
            data = path.read_bytes()
            require(hashlib.sha256(data).hexdigest()==item["sha256"], "Corrupt cache")
            return data
    request = urllib.request.Request(url,headers={"User-Agent":"AIVERSE-Genesis/0.1"})
    with urllib.request.urlopen(request,timeout=120) as reply:
        data = reply.read(item["size"]+1)
    require(hashlib.sha256(data).hexdigest()==item["sha256"], "Source changed, review before using")
    if cache is not None:
        cache.mkdir(parents=True,exist_ok=True)
        path.write_bytes(data)
    return data


def prepare_tree(files,cache=None):
    doc = json.loads(read(files["tree.gltf"],cache))
    data = bytearray(read(files[doc["buffers"][0].pop("uri")],cache))
    # Some plant packs contain a row of specimens. Keep the first authored mesh.
    node=doc["nodes"][0]
    require(node.get("mesh")==0 and not set(node).intersection({"matrix","children"}),
            "Unexpected plant transform")
    if "rotation" in node or "scale" in node:
        x,y,z,w=node.pop("rotation",[0,0,0,1])
        scale=node.pop("scale",[1,1,1])
        require(min(scale)>0 and np.allclose(scale,scale[0]),"Expected uniform scale")
        rot=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],
                      [2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],
                      [2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
        for kind,gain in (("POSITION",scale[0]),("NORMAL",1)):
            for idx in {p["attributes"][kind] for p in doc["meshes"][0]["primitives"]}:
                values=vectors(doc,data,idx)
                values[:]=(values @ rot.T)*gain
                doc["accessors"][idx].update(min=values.min(0).tolist(),max=values.max(0).tolist())
    if len(doc["nodes"])>1 or "translation" in node:
        node.pop("translation",None)
        doc.update(nodes=[node],meshes=doc["meshes"][:1],scenes=[{"nodes":[0]}],scene=0)
    for image in doc["images"]:
        pixels = read(files[image.pop("uri")],cache)
        data.extend(bytes(-len(data)%4))
        image["bufferView"]=len(doc["bufferViews"])
        doc["bufferViews"].append(dict(buffer=0,byteOffset=len(data),byteLength=len(pixels)))
        data.extend(pixels)
    for prim in doc["meshes"][0]["primitives"]:
        material=doc["materials"][prim["material"]]
        pbr=material["pbrMetallicRoughness"]
        # The branch material uses UV1. AIVERSE reserves this channel for lightmaps.
        if pbr["baseColorTexture"].get("texCoord",0)==1:
            prim["attributes"]["TEXCOORD_0"]=prim["attributes"].pop("TEXCOORD_1")
            for slot in [material.get("normalTexture",{}),material.get("occlusionTexture",{}),*pbr.values()]:
                if isinstance(slot,dict):
                    slot.pop("texCoord",None)
        if material.get("alphaMode")=="BLEND":
            material.update(alphaMode="MASK",alphaCutoff=.45)
    doc["buffers"][0]["byteLength"]=len(data)
    return pack(doc,data)


def source(key,cache=None):
    item=CATALOG[key]
    files=item["files"]
    return prepare_tree(files,cache) if item["group"]=="plants" else read(files,cache)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("specimen",choices=CATALOG)
    parser.add_argument("output",type=Path)
    args=parser.parse_args()
    asset=source(args.specimen)
    args.output.parent.mkdir(exist_ok=True,parents=True)
    with args.output.open("xb") as out:
        out.write(asset)


if __name__=="__main__":
    main()
