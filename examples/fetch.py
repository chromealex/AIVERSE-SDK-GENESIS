"""Fetch the three pinned CC0 source assets into a user-selected build directory."""
from pathlib import Path
import argparse
import hashlib
import json
import urllib.request
from urllib.parse import urlparse
from bake import pack, require


def read(item):
    url = item["url"]
    require(urlparse(url).hostname in ("grab3d.com","dl.polyhaven.org"), "Unexpected host")
    request = urllib.request.Request(url,headers={"User-Agent":"AIVERSE-Genesis/0.1"})
    with urllib.request.urlopen(request,timeout=120) as reply:
        data = reply.read(item["size"]+1)
    require(hashlib.sha256(data).hexdigest()==item["sha256"], "Source changed, review before using")
    return data


def prepare_tree(files):
    doc = json.loads(read(files["tree.gltf"]))
    data = bytearray(read(files[doc["buffers"][0].pop("uri")]))
    for image in doc["images"]:
        pixels = read(files[image.pop("uri")])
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


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("lineage",choices=["tree","deer","human"])
    parser.add_argument("output",type=Path)
    args=parser.parse_args()
    files=json.loads(Path(__file__).with_name("sources.json").read_text())[args.lineage]
    asset=prepare_tree(files) if args.lineage=="tree" else read(files)
    args.output.parent.mkdir(exist_ok=True,parents=True)
    with args.output.open("xb") as out:
        out.write(asset)


if __name__=="__main__":
    main()
