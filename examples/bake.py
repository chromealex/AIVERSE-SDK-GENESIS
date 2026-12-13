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


def deform_regions(v, n, extent, stations):
    """Integrate a smooth stretch field, then apply the exact normal transform."""
    params = np.array([[s[k] for k in ("level","stretch","width","depth")]
                       for s in stations],dtype=np.float64) / 10000
    require(params.shape==(5,4) and np.isfinite(params).all() and params[0,0]==0
            and params[-1,0]<=1 and np.all(np.diff(params[:,0])>0)
            and np.all(params[:,1:]>.1) and np.all(params[:,1:]<3), "Bad anatomy")
    if params[-1,0]<1:
        params=np.vstack((params,[1,*params[-1,1:]]))
    # GPU-TWIN: exempt — offline asset conversion. Bound scratch memory by chunk.
    levels=v[:,1].astype(np.float64)/extent
    start=0.
    for a,b in zip(params,params[1:]):
        span=(b[0]-a[0])*extent
        for offset in range(0,len(v),65536):
            points=v[offset:offset+65536]
            normals=n[offset:offset+65536]
            t=levels[offset:offset+65536]
            # Intervals are
            # evaluated using the original heights retained alongside the mesh.
            mask=(t>=a[0]) & ((t<b[0]) if b[0]<1 else (t<=1.00001))
            if not np.any(mask):
                continue
            x,_,z=points[mask].T
            u=np.clip((t[mask]-a[0])/(b[0]-a[0]),0,1)
            blend=u*u*(3-2*u)
            deriv=6*u*(1-u)/span
            dy,sx,sz=(a[1:,None]+(b[1:]-a[1:])[:,None]*blend)
            y=start + span*(a[1]*u+(b[1]-a[1])*u**3*(1-.5*u))
            nx,ny,nz=normals[mask].T
            nx=nx/sx
            nz=nz/sz
            ny=(ny-deriv*((b[2]-a[2])*nx*x+(b[3]-a[3])*nz*z))/dy
            normal=np.column_stack((nx,ny,nz))
            normals[mask]=normal/np.maximum(np.linalg.norm(normal,axis=1,keepdims=True),1e-10)
            points[mask]=np.column_stack((x*sx,y,z*sz))
        start+=span*(a[1]+b[1])*.5


def finish_material(mat, lineage):
    # The reference subjects are dielectrics. Preserve the authored
    # roughness texture and normal detail, including foliage cutout coverage.
    pbr=mat["pbrMetallicRoughness"]
    pbr["metallicFactor"]=0
    leaf="leaves" in mat.get("name","").lower()
    roughness=.88 if leaf else (.97 if lineage=="human" else .95)
    pbr["roughnessFactor"]=round(pbr.get("roughnessFactor",1)*roughness,5)
    normal=mat["normalTexture"]
    normal["scale"]=round(normal.get("scale",1)*(.82 if leaf else .95),5)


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
        if recipe["schema"]==2:
            deform_regions(v,n,float(high[1]-low[1]),recipe["stations"])
        else:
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
    if recipe["schema"]==2:
        for mat in doc["materials"]:
            finish_material(mat,recipe["lineage"])
    doc["nodes"][0].get("extras",{}).pop("dimensions_m",None)
    doc["asset"].setdefault("extras",{})["genesis"] = recipe
    size = np.max([v.max(0) for v,n in parts.values()],axis=0)-np.min(
        [v.min(0) for v,n in parts.values()],axis=0)
    return pack(doc,data), size.tolist()


def studio_floor(folder, height):
    """Separate matte sweep for contact shadows, excluded from specimen bounds."""
    vertices=[]
    normals=[]
    indices=[]
    segments=64
    for ring in range(12):
        a=min(9,max(0,ring-1))*np.pi/18
        radius=height*(1.4+.7*np.sin(a)) if ring else 0
        y=height*.7*(1-np.cos(a))-.001 + (2*height if ring==11 else 0)
        for i in range(segments):
            c,s=np.cos(2*np.pi*i/segments),np.sin(2*np.pi*i/segments)
            vertices.append([radius*c,y,radius*s])
            normals.append([-np.sin(a)*c,np.cos(a),-np.sin(a)*s])
            if ring:
                j=ring*segments+i
                k=ring*segments+(i+1)%segments
                indices.extend((j-segments,k,j))
                if ring>1:
                    indices.extend((j-segments,k-segments,k))
    block=bytearray()
    doc={"asset":{"version":"2.0"},"scene":0,"scenes":[{"nodes":[0]}],
         "nodes":[{"mesh":0}],"meshes":[{"primitives":[{"attributes":{"POSITION":0,"NORMAL":1},
         "indices":2,"material":0}]}],"materials":[{"pbrMetallicRoughness":{
         "metallicFactor":0,"roughnessFactor":.93,"baseColorFactor":[.30,.35,.365,1]}}],
         "bufferViews":[],"accessors":[]}
    for i,arr in enumerate((np.array(vertices,"<f4"),np.array(normals,"<f4"),np.array(indices,"<u2"))):
        doc["bufferViews"].append(dict(buffer=0,byteOffset=len(block),byteLength=arr.nbytes))
        acc=dict(bufferView=i,count=len(arr),componentType=5123 if i==2 else 5126,
                 type="SCALAR" if i==2 else "VEC3")
        if i==0:
            acc.update(min=arr.min(0).tolist(),max=arr.max(0).tolist())
        doc["accessors"].append(acc)
        block.extend(arr.tobytes())
    doc["buffers"]=[dict(byteLength=len(block))]
    (folder/"studio.glb").write_bytes(pack(doc,block))


def capture(bench, folder, lineage, size, regional=False, yaw=None, framing=None):
    x,y,z = framing if framing is not None else size
    angle = {"consumer":.42,"grazer":.38,"deer":1.12,"tree":.45,"human":.28}[lineage]
    if yaw is not None:
        angle=yaw
    dist = max(x,y,z)*2.12
    scene = dict(model="specimen.glb",width=2048,height=2048,near=.02,far=dist*5,
                 fovYDegrees=34,materialQuality="high",shadowMapSize=2048,
                 clearColor=[.37,.42,.46],sunDirection=[.65,.85,.48],
                 sunColor=[1,.94,.84],sunIntensity=1.65,skyColor=[.57,.65,.76],
                 groundColor=[.33,.29,.26],fogColor=[.42,.5,.56],
                 cameras=[dict(name="reference",eye=[dist*np.sin(angle),y*.62,dist*np.cos(angle)],
                               target=[0,y*.5,0])])
    if regional:
        if lineage=="consumer":
            scene["cameras"][0]["eye"][1]=y*.5+.43*dist
        if lineage=="tree" and y<.65*max(x,z):
            scene["cameras"][0]["eye"][1]=y*.5+.55*dist
        studio_floor(folder,max(size))
        scene["models"]=[dict(path="studio.glb",collide=False)]
        scene.update(sunDirection=[.65,.91,.7],sunIntensity=1.48,
                     skyColor=[.53,.61,.70],shadowSoftness=2)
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
    parser.add_argument("--anatomy",action="store_true",help="Use regional proportions and PBR studio rendering")
    args=parser.parse_args()
    command=[args.bridge.resolve(),args.request]
    if args.anatomy:
        command.append("--anatomy")
    recipe=json.loads(subprocess.check_output(command))
    require(recipe["schema"]==(2 if args.anatomy else 1),"Wrong bridge version")
    source=args.source.read_bytes()
    recipe["input"]=json.loads(args.request)
    recipe["sourceSha256"]=hashlib.sha256(source).hexdigest()
    export(source,recipe,args.bench,args.output)


def export(source,recipe,bench,output,yaw=None):
    result,size=bake(source,recipe)
    save_capture(result,size,recipe,bench,output,yaw)


def save_capture(result,size,recipe,bench,output,yaw=None,framing=None):
    dest=output.resolve()
    require(not dest.exists(),"Choose a new output directory")
    dest.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as temp:
        folder=Path(temp)
        (folder/"specimen.glb").write_bytes(result)
        capture(bench.resolve(),folder,recipe["lineage"],size,recipe["schema"]>=2,yaw,framing)
        report=dict(recipe=recipe,sizeMetres=size)
        for ext in ("glb","png"):
            report[ext+"Sha256"]=hashlib.sha256((folder/("specimen."+ext)).read_bytes()).hexdigest()
        (folder/"result.json").write_text(json.dumps(report,indent=2)+"\n")
        folder.rename(dest)


if __name__=="__main__":
    main()
