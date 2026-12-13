"""Bake one reviewed static specimen and capture the resulting GLB with AIVERSE."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import tempfile

import numpy as np


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def unpack(blob):
    magic, version, total, size, kind = struct.unpack_from("<5I", blob)
    require((magic, version, total, kind) == (0x46546C67, 2, len(blob), 0x4E4F534A), "Invalid GLB")
    length, kind = struct.unpack_from("<2I", blob, 20 + size)
    require(kind == 0x004E4942 and length + size + 28 == total, "Expected embedded binary data")
    return json.loads(blob[20:20+size]), bytearray(blob[28+size:])


def pack(doc, data):
    text = json.dumps(doc, separators=(",", ":"), allow_nan=False).encode()
    text += b" " * (-len(text) % 4)
    data.extend(bytes(-len(data) % 4))
    return (struct.pack("<5I", 0x46546C67, 2, 28+len(text)+len(data), len(text), 0x4E4F534A)
            + text + struct.pack("<2I", len(data), 0x004E4942) + data)


def vectors(doc, data, index):
    acc = doc["accessors"][index]
    view = doc["bufferViews"][acc["bufferView"]]
    require(acc["componentType"] == 5126 and acc["type"] == "VEC3" and "sparse" not in acc,
            "Expected dense float positions and normals")
    stride = view.get("byteStride", 12)
    start = acc.get("byteOffset", 0)
    count = acc["count"]
    require(view["buffer"] == 0 and stride >= 12 and count > 0 and start >= 0
            and start + (count-1)*stride + 12 <= view["byteLength"], "Bad attribute span")
    out = np.ndarray((count, 3), dtype="<f4", buffer=data,
                     offset=view.get("byteOffset", 0)+start, strides=(stride, 4))
    require(np.isfinite(out).all(), "Nonfinite mesh")
    return out


def bake(blob, recipe):
    doc, data = unpack(blob)
    require(len(doc["nodes"]) == len(doc["meshes"]) == 1 and doc["nodes"][0].get("mesh")==0,
            "Supply one static mesh baked to Y-up metres")
    require(not doc.get("animations") and not doc.get("skins") and
            not set(doc["nodes"][0]).intersection({"matrix","translation","rotation","scale"}),
            "Apply transforms and remove the rig before baking")
    require(len(doc["buffers"]) == 1 and "uri" not in doc["buffers"][0] and
            all("bufferView" in image for image in doc["images"]), "Embed all source assets")
    parts = {}
    for prim in doc["meshes"][0]["primitives"]:
        mat = doc["materials"][prim["material"]]
        pbr = mat["pbrMetallicRoughness"]
        for texture in (pbr["baseColorTexture"], mat["normalTexture"], pbr["metallicRoughnessTexture"]):
            image = doc["images"][doc["textures"][texture["index"]]["source"]]
            require(image.get("mimeType") in ("image/png","image/jpeg"), "Use embedded PNG/JPEG maps")
        attrs = prim["attributes"]
        require(not prim.get("targets") and "TANGENT" not in attrs and "TEXCOORD_0" in attrs,
                "Static mesh required, leave tangent generation to the loader")
        key = attrs["POSITION"], attrs["NORMAL"]
        if key in parts:
            continue
        require(all(not set(key).intersection(old) for old in parts), "Ambiguous shared attributes")
        parts[key] = tuple(vectors(doc,data,i) for i in key)
    low = np.min([v.min(0) for v,n in parts.values()],axis=0)
    high = np.max([v.max(0) for v,n in parts.values()],axis=0)
    require(np.all(high>low), "Empty specimen")
    origin = (high+low)*.5
    origin[1] = low[1]
    height, width, taper = (recipe[k]/10000 for k in ("height10000","width10000","taper10000"))
    # GPU-TWIN: exempt — offline asset bake only. A single pass in source space
    # applies the height-dependent lateral scale and its inverse transpose.
    for (pos, normal), (v, n) in parts.items():
        require(v.shape==n.shape, "Mismatched positions and normals")
        v -= origin
        slope = taper / (high[1]-low[1])
        radial = width + slope*v[:,1]
        n[:,0] /= radial
        n[:,2] /= radial
        # Put more of the height change below the shoulder, preserving head proportions.
        t = v[:,1] / (high[1]-low[1])
        bend = (height-1) * (.2 if recipe["lineage"]=="tree" else .75)
        vertical = height + bend*(1-2*t)
        n[:,1] = (n[:,1] - slope*(n[:,0]*v[:,0]+n[:,2]*v[:,2])) / vertical
        n /= np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-10)
        v[:,0] *= radial
        v[:,2] *= radial
        v[:,1] *= height + bend*(1-t)
        for index, values in ((pos,v),(normal,n)):
            doc["accessors"][index].update(min=values.min(0).tolist(), max=values.max(0).tolist())
    doc["nodes"][0].get("extras",{}).pop("dimensions_m",None)
    doc["asset"].setdefault("extras",{})["genesis"] = recipe
    size = np.max([v.max(0) for v,n in parts.values()],axis=0)-np.min(
        [v.min(0) for v,n in parts.values()],axis=0)
    return pack(doc,data), size.tolist()


def capture(bench, folder, lineage, size):
    x,y,z = size
    angle = {"deer":1.12,"tree":.45,"human":.28}[lineage]
    dist = max(x,y,z)*2.12
    scene = dict(model="specimen.glb",width=2048,height=2048,near=.02,far=dist*5,
                 fovYDegrees=34,materialQuality="high",shadowMapSize=2048,
                 clearColor=[.37,.42,.46],sunDirection=[.65,.85,.48],
                 sunColor=[1,.94,.84],sunIntensity=1.65,skyColor=[.57,.65,.76],
                 groundColor=[.33,.29,.26],fogColor=[.42,.5,.56],
                 cameras=[dict(name="reference",eye=[dist*np.sin(angle),y*.62,dist*np.cos(angle)],
                               target=[0,y*.5,0])])
    (folder/"scene.json").write_text(json.dumps(scene))
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        tmp=Path(temp)
        ppm=tmp/"frame.ppm"
        subprocess.run([bench,"--scene",folder/"scene.json","--profile","full","--samples","30",
                        "--warmup","8","--output",tmp/"report.json","--capture",ppm],check=True)
        require(ppm.is_file(), "No render captured")
        subprocess.run(["ffmpeg","-v","error","-i",ppm,"-frames:v","1","-map_metadata","-1",folder/"specimen.png"],check=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("bench",type=Path)
    parser.add_argument("source",type=Path)
    parser.add_argument("request",help="GENESIS request JSON")
    parser.add_argument("output",type=Path)
    args=parser.parse_args()
    recipe=json.loads(subprocess.check_output([args.bridge.resolve(),args.request]))
    source=args.source.read_bytes()
    recipe["input"]=json.loads(args.request)
    recipe["sourceSha256"]=hashlib.sha256(source).hexdigest()
    result,size=bake(source,recipe)
    dest=args.output.resolve()
    require(not dest.exists(),"Choose a new output directory")
    dest.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as temp:
        folder=Path(temp)
        (folder/"specimen.glb").write_bytes(result)
        capture(args.bench.resolve(),folder,recipe["lineage"],size)
        report=dict(recipe=recipe,sizeMetres=size)
        for ext in ("glb","png"):
            report[ext+"Sha256"]=hashlib.sha256((folder/("specimen."+ext)).read_bytes()).hexdigest()
        (folder/"result.json").write_text(json.dumps(report,indent=2)+"\n")
        folder.rename(dest)


if __name__=="__main__":
    main()
