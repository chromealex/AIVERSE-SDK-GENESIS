"""NASA / DigitalSpace astronaut adapted for the GENESIS first-person suit.

Source https://assets.science.nasa.gov/content/dam/science/cds/3d/resources/model/astronaut/Astronaut.glb
Regenerate with DracoPy 2.2.0 using python3 web_suit.py. Serving needs no decoder.
"""
# GPU-TWIN: exempt — optional offline glTF conversion.
from hashlib import sha256
from io import BytesIO
from pathlib import Path

import numpy as np
from PIL import Image

from geometry import check, pack, require, unpack

CRAFT = Path(__file__).resolve().parents[3] / "docs/lunar/craft"
BAKED = CRAFT / "astronaut-rig.glb"
SOURCE = "d18c141410542b935113d1c25a9271d90c40d44015a64295b7b68a30f0ce2820"


def suit():
    result = BAKED.read_bytes()
    check(result)
    return result


def bake():
    import DracoPy
    source = (CRAFT / "astronaut.glb").read_bytes()
    require(sha256(source).hexdigest() == SOURCE, "Unexpected astronaut source")
    src, raw = unpack(source)
    doc = dict(asset=dict(version="2.0", generator="GENESIS EVA", copyright="Adapted from NASA / DigitalSpace"),
               scene=0, scenes=[dict(nodes=[0])], nodes=[], meshes=[dict(primitives=[])],
               materials=[], textures=[], images=[], accessors=[], bufferViews=[])
    data = bytearray()

    def view(payload):
        data.extend(bytes(-len(data) % 4))
        doc["bufferViews"].append(dict(buffer=0, byteOffset=len(data), byteLength=len(payload)))
        data.extend(payload)
        return len(doc["bufferViews"])-1

    def attr(values, kind, ids=False):
        a = np.asarray(values, dtype="<u2" if ids else "<f4")
        entry = dict(bufferView=view(a.tobytes()), type=kind, count=len(a),
                     componentType=5123 if ids else 5126)
        if kind == "VEC3":
            entry.update(min=a.min(0).tolist(), max=a.max(0).tolist())
        doc["accessors"].append(entry)
        return len(doc["accessors"])-1

    def texture(rgb):
        out = BytesIO()
        Image.fromarray(np.clip(rgb, 0, 255).astype("uint8")).save(out, "PNG")
        doc["images"].append(dict(bufferView=view(out.getvalue()), mimeType="image/png"))
        doc["textures"].append(dict(source=len(doc["images"])-1))
        return dict(index=len(doc["textures"])-1)

    # The compressed body has only four usable U values. Replace the broken
    # chart with metric face projections and a fine repeating stitched weave.
    y, x = np.indices((256, 256))
    seam = np.minimum(x, 256-x)
    thread = (abs(seam-4)<2) & (y%12<8)
    weave = np.sin(x*np.pi/2)*np.cos(y*np.pi/2)
    relief = .08*weave+.18*thread-.24*(seam<2)
    normal = np.stack([np.roll(relief, 1, i)-np.roll(relief, -1, i) for i in (1, 0)]
                      + [np.ones_like(relief)], axis=-1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
    tint = 237+weave*10-40*(seam<2)+14*thread
    doc["materials"].append(dict(name="Stitched pressure garment",
        pbrMetallicRoughness=dict(baseColorTexture=texture(np.repeat(tint[..., None], 3, 2)),
                                  roughnessFactor=.81, metallicFactor=.035),
        normalTexture=texture(127.5*(1+normal))))
    doc["materials"].append(dict(name="Sun visor",
        pbrMetallicRoughness=dict(baseColorFactor=[.93,.44,.066,1], roughnessFactor=.17, metallicFactor=.61)))

    # Rest pivots are in model space. The garment is skinned to the same
    # InputFlow-driven node transforms in all poses, including the jumps.
    origins = []
    names = {}

    def joint(name, parent, position):
        i = len(origins)
        names[name] = i
        origins.append(np.array(position))
        node = dict(name=name)
        if parent:
            j = names[parent]
            doc["nodes"][j].setdefault("children", []).append(i)
            node.update(translation=(origins[i]-origins[j]).tolist())
        doc["nodes"].append(node)

    joint("Root", None, (0, 0, 0))
    joint("Hips", "Root", (0, .94, 0))
    joint("Spine", "Hips", (0, 1.04, 0))
    joint("Head", "Spine", (0, 1.56, 0))
    for sign, side in ((1, "L"), (-1, "R")):
        joint("Arm"+side, "Spine", (.31*sign, 1.427, 0))
        joint("Forearm"+side, "Arm"+side, (.374*sign, 1.147, 0))
        joint("Thigh"+side, "Hips", (.144*sign, .94, 0))
        joint("Shin"+side, "Thigh"+side, (.185*sign, .531, 0))
        joint("Foot"+side, "Shin"+side, (.214*sign, .13, 0))
    bind = np.tile(np.eye(4), (len(origins), 1, 1))
    bind[:, 3, :3] = -np.array(origins)
    doc["skins"] = [dict(joints=list(range(len(origins))), inverseBindMatrices=attr(bind, "MAT4"))]
    doc["nodes"][0].update(mesh=0, skin=0)

    for material, primitive in enumerate(src["meshes"][0]["primitives"]):
        index = primitive["extensions"]["KHR_draco_mesh_compression"]["bufferView"]
        v = src["bufferViews"][index]
        mesh = DracoPy.decode(bytes(raw[v["byteOffset"]:][:v["byteLength"]]))
        ids = mesh.faces.ravel()
        p = mesh.points[ids][:, [0, 2, 1]]*[1, 1, -1]
        n = mesh.normals[ids][:, [0, 2, 1]]*[1, 1, -1]
        x, y, z = p.T.copy()
        a = abs(x)
        s = np.sign(x)
        # Repose the source T-pose around each shoulder. Preserve clearance
        # between the upper arms, life support backpack and waist.
        blend = np.clip((a-9)/5, 0, 1)*np.clip((y-11)/3, 0, 1)*np.clip((z+2)/2, 0, 1)
        blend[a>14] = 1  # Fully include the lowered glove fingertips.
        blend[y>23.25] = 0
        angle = -s*1.35*blend
        c, t = np.cos(angle), np.sin(angle)
        p[:, 0] = 12*s+c*(x-12*s)-t*(y-17.5)
        p[:, 1] = 17.5+t*(x-12*s)+c*(y-17.5)
        n[:, 0], n[:, 1] = c*n[:, 0]-t*n[:, 1], t*n[:, 0]+c*n[:, 1]
        p = (p+[0, 37.13140106, -3.4])*(1.94/74.2627)
        p[:, 1] = np.maximum(0, p[:, 1])
        n /= np.linalg.norm(n, axis=1, keepdims=True)

        w = np.zeros((len(p), len(origins)))
        head = (y>23.25) & (a<10) & (z>-1.2)
        w[:, names["Head"]] = head | bool(material)
        w[:, names["Spine"]] = 1-w[:, names["Head"]]
        for sign, side in ((1, "L"), (-1, "R")):
            arm = blend*(s==sign)*(~head)
            elbow = np.clip((a-20)/5, 0, 1)
            w[:, names["Arm"+side]] = arm*(1-elbow)
            w[:, names["Forearm"+side]] = arm*elbow
            leg = np.clip((-y-1)/7, 0, 1)*(s==sign)*(z>-7)
            knee = np.clip((-y-14)/6, 0, 1)
            boot = np.clip((-y-30)/4, 0, 1)
            w[:, names["Thigh"+side]] = leg*(1-knee)
            w[:, names["Shin"+side]] = leg*(knee-boot)
            w[:, names["Foot"+side]] = leg*boot
            w[:, names["Spine"]] -= arm+leg
        j = np.argsort(-w, axis=1)[:, :4]
        weights = np.take_along_axis(w, j, axis=1)
        require(np.allclose(weights.sum(1), 1) and weights.min()>=0, "Invalid rig weights")

        # Linear vertex dye and a graded dust layer on boots and lower legs.
        rgb = np.tile([.85, .83, .78], (len(p), 1))
        rgb[(a>26)&(a<28)] = [.07, .16, .33]
        rgb[(a>28)|(y<-30)] = [.42, .41, .40]
        rgb[(y<-35.7)|((y>21)&(y<23)&(z>9))] = [.062, .065, .069]
        dust = np.clip((-y-19)/18, 0, 1)**2*(.68+.21*np.sin(297*p[:, 0]+139*p[:, 2]))
        rgb += dust[:, None]*([.19, .18, .17]-rgb)
        attrs = dict(POSITION=attr(p, "VEC3"), NORMAL=attr(n, "VEC3"),
                     JOINTS_0=attr(j, "VEC4", True), WEIGHTS_0=attr(weights, "VEC4"))
        if not material:
            axis = np.repeat(abs(n.reshape(-1, 3, 3).mean(1)).argmax(1), 3)
            u = np.eye(3)[(axis+1)%3]
            v = np.eye(3)[(axis+2)%3]
            uv = np.stack(((p*u).sum(1), (p*v).sum(1)), 1)/.163
            tan = np.cross(v, n)
            length = np.linalg.norm(tan, axis=1)
            tan[length<1.e-6] = u[length<1.e-6]
            tan /= np.linalg.norm(tan, axis=1, keepdims=True)
            attrs.update(COLOR_0=attr(np.column_stack((rgb, np.ones(len(p)))), "VEC4"),
                         TEXCOORD_0=attr(uv, "VEC2"), TANGENT=attr(np.column_stack((tan, np.ones(len(p)))), "VEC4"))
        doc["meshes"][0]["primitives"].append(dict(attributes=attrs,
            indices=attr(np.arange(len(p)), "SCALAR", True), material=material))
    doc["buffers"] = [dict(byteLength=len(data))]
    blob = pack(doc, data)
    check(blob)
    BAKED.write_bytes(blob)


if __name__ == "__main__":
    bake()
