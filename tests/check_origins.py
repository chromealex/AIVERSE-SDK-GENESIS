"""Audit independent GENESIS origins in both numeric modes and the reference captures."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"examples"))
from bake import require, unpack


# Independent reconstructions of the scenario inputs. Place preset last so that
# the parser also has to respect earlier overrides of a preset default.
CONTROLS={
    "earth": dict(gravityMilliG=1000,preset="superEarth"),
    "superEarth": dict(gravityMilliG=2000,preset="earth"),
    "ocean": dict(oceanPermille=970,rainMm=1750,waterVaporPpm=15000,preset="earth"),
    "redStar": dict(redPermille=880,radiationPermille=1700,lightPermille=800,preset="earth"),
    "locked": dict(locked=1,rainMm=330,tiltTenths=0,lightPermille=700,preset="earth"),
    "alteredAir": dict(carbonDioxidePpm=1000,oxygenPermille=175,pressurePa=113000,preset="earth"),
}


def simulate(bridge,planet):
    raw=subprocess.check_output([bridge,json.dumps(planet),"--origins"])
    state=json.loads(raw)
    require(state["schema"]==6 and state["experiment"]=="origins" and
            state["lineage"]=="consumer" and state["preset"]==planet["preset"],"Wrong experiment")
    require(state["generation"]==planet.get("generations",192),"Wrong generation")
    require(type(state["count"]) is int and type(state["energyMilli"]) is int,"Invalid population")
    if state["status"]=="extinct":
        require(0<state["extinctAt"]<=state["generation"] and state["count"]==0 and
                "anatomy" not in state,"Extinction record inconsistent")
    else:
        require(state["status"]=="living" and state["count"]>0 and state["extinctAt"]==-1,
                "Invalid surviving population")
        a=state["anatomy"]
        for field in ("segments","appendages","sensors","lengthMm","widthMm","depthMm","reachMm"):
            require(type(a[field]) is int and a[field]>=0,"Invalid anatomy field "+field)
        require(min(a[k] for k in ("segments","lengthMm","widthMm","depthMm"))>0,
                "Zero-sized body")
        require(type(a["bilateral"]) is bool and
                a["limb"] in ("none","pad","paddle","strut","filament") and
                a["feeding"] in ("filter","graze","absorb","hunt"),"Invalid body plan")
    history=state["history"]
    ticks=[row["generation"] for row in history]
    require(ticks[0]==0 and ticks[-1]==state["generation"] and ticks==sorted(set(ticks)),
            "History has missing or unordered endpoints")
    require(all(history[-1].get(k)==state.get(k) for k in ("count","energyMilli","anatomy")),
            "History and final population disagree")
    for row in history:
        living=state["extinctAt"]==-1 or row["generation"]<state["extinctAt"]
        require((row["count"]>0)==living==("anatomy" in row),"Inconsistent extinction history")
    return state


def inspect(blob,size,recipe):
    doc,data=unpack(blob)
    require(doc["asset"]["extras"]["genesis"]==recipe,"GLB and recipe differ")
    require(len(doc["skins"])==1 and not doc.get("animations"),"Expected one static skin")
    require(len(doc["meshes"])==1 and doc["nodes"][0]["skin"]==doc["nodes"][0]["mesh"]==0,
            "Missing mesh or skin binding")

    def read(index,kind,component=5126):
        a=doc["accessors"][index]
        view=doc["bufferViews"][a["bufferView"]]
        require(a["type"]==kind and a["componentType"]==component and a["count"]>0,
                "Unexpected attribute")
        columns={"SCALAR":1,"VEC2":2,"VEC3":3,"VEC4":4,"MAT4":16}[kind]
        dtype=np.dtype({5123:"<u2",5125:"<u4",5126:"<f4"}[component])
        start=view.get("byteOffset",0)
        require(0<=start and start+view["byteLength"]<=len(data) and
                a["count"]*columns*dtype.itemsize==view["byteLength"] and
                not a.get("byteOffset") and not view.get("byteStride"),"Invalid packed span")
        values=np.frombuffer(data,dtype,columns*a["count"],start).reshape(-1,columns)
        require(np.isfinite(values).all(),"Non-finite glTF data")
        return values

    rig=doc["skins"][0]
    form=recipe["anatomy"]
    names={"root","intake"}
    if form["bilateral"]:
        names.update(f"section{i}" for i in range(form["segments"]))
    else:
        names.add("core")
    names.update(f"sensor{i}" for i in range(form["sensors"]))
    names.update(part+str(i) for i in range(form["appendages"]) for part in ("arm","tip"))
    require(names=={doc["nodes"][i]["name"] for i in rig["joints"]},
            "Skin topology does not express the selected anatomy")
    inverse=read(rig["inverseBindMatrices"],"MAT4").reshape(-1,4,4).transpose(0,2,1)
    require(len(inverse)==len(set(rig["joints"]))==len(rig["joints"]),"Bad joint count")
    parents={child:k for k,node in enumerate(doc["nodes"]) for child in node.get("children",[])}
    poses={}
    for node,bind in zip(rig["joints"],inverse):
        local=np.eye(4)
        local[:3,3]=doc["nodes"][node]["translation"]
        poses[node]=local if node==rig["skeleton"] else poses[parents[node]]@local
        require(np.allclose(poses[node]@bind,np.eye(4),atol=2e-6),"Wrong inverse bind")

    points=[]
    for primitive in doc["meshes"][0]["primitives"]:
        fields=primitive["attributes"]
        xyz=read(fields["POSITION"],"VEC3")
        normal=read(fields["NORMAL"],"VEC3")
        uv=read(fields["TEXCOORD_0"],"VEC2")
        joints=read(fields["JOINTS_0"],"VEC4",5123)
        weights=read(fields["WEIGHTS_0"],"VEC4")
        require(len(xyz)==len(uv)==len(normal)==len(joints)==len(weights),"Inconsistent vertex count")
        require(np.allclose(np.linalg.norm(normal,axis=1),1),"Invalid normals")
        require(joints.max()<len(poses) and weights.min()>=0 and np.allclose(weights.sum(axis=1),1),
                "Invalid skin weights")
        mat=doc["materials"][primitive["material"]]
        if "normalTexture" in mat:
            tangent=read(fields["TANGENT"],"VEC4")
            require(np.allclose(np.linalg.norm(tangent[:,:3],axis=1),1) and
                    np.allclose(np.sum(tangent[:,:3]*normal,axis=1),0,atol=1e-5) and
                    np.all(abs(tangent[:,3])==1),"Invalid tangent basis")
        tri=read(primitive["indices"],"SCALAR",5125).reshape(-1,3)
        require(primitive.get("mode",4)==4 and tri.max()<len(xyz),"Invalid triangle indices")
        a,b,c=xyz[tri.T]
        require(np.all(np.linalg.norm(np.cross(b-a,c-a),axis=1)>0),"Degenerate triangle")
        points.append(xyz)
    p=np.concatenate(points)
    require(np.allclose(np.ptp(p,axis=0),size,atol=1e-6) and abs(p[:,1].min())<1e-6,
            "Bounds or ground mismatch")
    # Compare vertex positions independently from the embedded provenance.
    return hashlib.sha256(p.tobytes()).digest()


def capture(folder,blob,size,recipe):
    report=json.loads((folder/"result.json").read_text())
    scene=json.loads((folder/"scene.json").read_text())
    require(report["recipe"]==recipe and report["sizeMetres"]==size,"Wrong captured recipe")
    require(scene["model"]=="specimen.glb" and (folder/"specimen.glb").read_bytes()==blob,
            "Captured model and replay differ")
    png=(folder/"specimen.png").read_bytes()
    require(png[:8]==b"\x89PNG\r\n\x1a\n" and
            struct.unpack_from(">II",png,16)==(scene["width"],scene["height"])==(2048,2048),
            "Wrong screenshot dimensions")
    for ext,raw in (("png",png),("glb",blob)):
        require(hashlib.sha256(raw).hexdigest()==report[ext+"Sha256"],"Capture digest mismatch")
    # Decode actual pixels with the same tool used for capture. Metadata or a
    # different PNG compression level should not count as a different image.
    pixels=subprocess.check_output(
        ["ffmpeg","-v","error","-xerror","-i","pipe:0","-vf","scale=128:128",
         "-pix_fmt","rgb24","-frames:v","1","-f","rawvideo","pipe:1"],input=png)
    rgb=np.frombuffer(pixels,np.uint8).reshape(128,128,3)
    require(rgb.std(axis=(0,1)).max()>2,"Blank capture")
    return hashlib.sha256(pixels).digest()


DRY={"preset":"earth","rainMm":0}


def native_controls(bridge):
    states={}
    founder=None
    for key,control in CONTROLS.items():
        planet={"preset":key}
        start=simulate(bridge,dict(planet,generations=0))
        form=start["anatomy"]
        if founder is None:
            founder=form
        require(form==founder and form["segments"]==1 and form["limb"]=="none" and
                form["appendages"]==form["sensors"]==0 and form["feeding"]=="absorb",
                "Different or specialised starting anatomy")
        final=simulate(bridge,planet)
        require(final["status"]=="living" and final["history"][0]==start["history"][0]
                and final["anatomy"]!=founder,"No progression from common starting traits")
        require(final==simulate(bridge,planet),"Native replay differs for "+key)
        require(dict(final,preset=control["preset"])==simulate(bridge,control),
                "Selection depends on the preset name for "+key)
        states[key]=final
    forms={json.dumps(s["anatomy"],sort_keys=True) for s in states.values()}
    require(len(forms)==len(CONTROLS),"Duplicate phenotypes")
    state=simulate(bridge,DRY)
    require(state["status"]=="extinct","Expected consumer extinction")
    tick=state["extinctAt"]
    before=simulate(bridge,dict(DRY,generations=tick-1))
    after=simulate(bridge,dict(DRY,generations=tick))
    require(before["status"]=="living" and after["extinctAt"]==tick and
            after["history"][-1] in state["history"],"Wrong extinction boundary")
    print(bridge.name,len(forms),"distinct anatomies, dry extinction at",tick,flush=True)
    return states


def exports(bridge,states,captures):
    from origins import develop
    meshes=set()
    images=set()
    for key,control in CONTROLS.items():
        planet={"preset":key}
        blob,size,recipe=develop(bridge,planet)
        require(recipe==dict(states[key],input=planet,seed=17),"Python changed native selection")
        meshes.add(inspect(blob,size,recipe))
        require((blob,size,recipe)==develop(bridge,planet),"Same-mode replay differs for "+key)
        if captures:
            images.add(capture(captures/key,blob,size,recipe))
        # Isolate the preset string. Rebuilding the same physical conditions
        # under another name must preserve selection, geometry and materials.
        alternative,dims,other=develop(bridge,control)
        require(other==dict(recipe,preset=control["preset"],input=control) and dims==size,
                "Selection depends on the preset name for "+key)
        doc,data=unpack(blob)
        alt,binary=unpack(alternative)
        alt["asset"]["extras"]["genesis"]=recipe
        require(doc==alt and data==binary,"Rendering depends on the preset name for "+key)
        print(bridge.name,key,states[key]["count"],np.round(size,3),flush=True)
    require(len(meshes)==len(CONTROLS),"Duplicate meshes")
    if captures:
        require(len(images)==len(CONTROLS),"Duplicate captures")
    try:
        develop(bridge,DRY)
    except ValueError as exc:
        require("extinct" in str(exc).lower(),"Unexpected export failure")
    else:
        raise ValueError("A dead population produced a model")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    parser.add_argument("captures",type=Path,nargs="?",help="Reference capture root for specimens0")
    parser.add_argument("--native-only",action="store_true",help="Only check the two simulation bridges")
    args=parser.parse_args()
    if args.native_only and args.captures:
        parser.error("--native-only does not read captures")
    bridges=[args.native/f"specimens{mode}" for mode in (0,1)]
    runs=[native_controls(bridge) for bridge in bridges]
    for key in CONTROLS:
        require(runs[0][key]["anatomy"]==runs[1][key]["anatomy"],
                "Different final anatomy across numeric modes for "+key)
    if not args.native_only:
        for i,bridge in enumerate(bridges):
            exports(bridge,runs[i],args.captures if i==0 else None)
