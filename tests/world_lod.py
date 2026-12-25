"""ROADMAP 3/4/6: check real world recipes and all three skinned animal exports."""
from hashlib import sha256
from pathlib import Path
import sys
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"examples"))
from bake import unpack, vectors
from gltf_check import check
import world


def run(bridge):
    request={"preset":"earth","seed":7,"creatures":[{"role":"grazer"},{"role":"predator"}]}
    hashes=[]
    previous={}
    rigs={}
    clips={}
    for lod in range(3):
        reply,animals,skipped=world.develop(bridge,request,lod=lod)
        assert reply["schema"]==30 and not skipped and len(animals)==2
        for animal,blob,size,recipe in animals:
            role=animal["role"]
            report=check(blob)
            assert [a["name"] for a in report["animations"]]==["Walk","WalkRootMotion","Idle"]
            doc,data=unpack(blob)
            assert doc["nodes"][0]["name"]==role.capitalize()
            assert doc["nodes"]==rigs.setdefault(role,doc["nodes"])
            gait=recipe["gait"]
            info=world.wild_metadata(recipe)
            assert info["forward"]=="+X" and info["ground"]==0
            assert np.isclose(info["cycle"],gait["clips"][0]["durationUs"]/1e6)
            assert abs(info["stride"]-info["cycle"]*info["speed"])<1e-5
            assert gait["legCount"]==4
            assert gait["froudePermille"]==(160 if role=="predator" else 250)
            assert gait["checks"]["minContacts"]>=2
            assert gait["checks"]["unreachable"]==0
            print(role,gait["speedUmPerSecond"],gait["checks"])
            keys=[]
            for anim in doc["animations"]:
                for sampler in anim["samplers"]:
                    for k in ("input","output"):
                        view=doc["bufferViews"][doc["accessors"][sampler[k]]["bufferView"]]
                        start=view.get("byteOffset",0)
                        keys.append(bytes(data[start:start+view["byteLength"]]))
            assert keys==clips.setdefault(role,keys)
            parts=doc["meshes"][0]["primitives"]
            triangles=sum(doc["accessors"][p["indices"]]["count"] for p in parts)//3
            points=np.vstack([vectors(doc,data,p["attributes"]["POSITION"]) for p in parts])
            assert abs(points[:,1].min())<.001
            if lod:
                count,bounds=previous[role]
                assert triangles<count*.5 and np.allclose(size,bounds,rtol=.03)
            previous[role]=(triangles,size)
            # The two simulators round historical climate and population samples
            # differently. Preserve them in the GLB and compare the entire binary
            # payload (geometry, textures, bind matrices, tracks) and rig instead.
            hashes.append((sha256(data).hexdigest(),doc["nodes"],doc["animations"]))
            print(role,lod,triangles,"triangles",np.round(size,3))
    # The scene export adds only the native gait ladder and its bidirectional links.
    _,fast,skipped=world.develop(bridge,request,lod=2,gaits=True)
    assert not skipped and len(fast)==2
    for animal,blob,_,recipe in fast:
        doc,data=unpack(blob)
        info=world.wild_metadata(recipe)
        ladder=info["gaits"]
        assert [r["name"] for r in ladder]==["Walk","Trot","Gallop"]
        assert info["speed"]==ladder[0]["speed"]<ladder[1]["speed"]<ladder[2]["speed"]
        assert doc["nodes"]==rigs[animal["role"]]
        names=[a["name"] for a in check(blob)["animations"]]
        assert names==["Walk","WalkRootMotion","Idle","Trot","Gallop",
                       "WalkToTrot","TrotToWalk","TrotToGallop","GallopToTrot"]
        hashes.append((sha256(data).hexdigest(),info,doc["animations"]))
    def elevation(role):
        head=next(n for n in rigs[role] if n["name"]=="head")
        x,y,_=head["translation"]
        return np.arctan2(y,x)
    assert elevation("predator")<elevation("grazer")-.3
    return hashes


if __name__=="__main__":
    assert len(sys.argv)==3
    first=run(sys.argv[1])
    assert first==run(sys.argv[2])
    print("All eight binary payloads, rigs and clip layouts identical in both numeric modes")
