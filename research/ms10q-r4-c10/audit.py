"""R4 offline field-to-PBR audit, no writes or rendering."""
from collections import Counter
import math
import struct

from morphospace import covers, textures, traits
from morphospace_geometry import decode, require
import morphospace_materials as q1


def sources(plan, raw, primitives, distance):
    ids = raw["indices"]
    xyz = raw["positions"]
    parts = {p["id"]:p for p in plan["parts"]}
    rank = {key:i for i,key in enumerate(parts)}
    require([p["owner"] for p in primitives] ==
            [p["id"] for p in plan["parts"] for _ in p["points"][1:]], "primitive roster")
    require(ids and len(ids)%3 == 0 and all(type(i) is int and 0 <= i < len(xyz)
                                            for i in ids), "extracted indices")
    votes = [Counter() for _ in xyz]
    owners = []
    for i in range(0,len(ids),3):
        tri = sorted(ids[i:i+3])
        center = tuple(((a+b)+c)/3 for a,b,c in zip(*(xyz[j] for j in tri)))
        best, winner = math.inf, None
        for primitive in primitives:
            d = distance(primitive, center)
            require(math.isfinite(d), "nonfinite witness")
            if d < best:
                best, winner = d, primitive["owner"]
        owners.append(winner)
        for j in tri:
            votes[j][winner] += 1
    require(all(votes) and set(owners)==set(parts), "lost source")
    colors = [parts[max(v,key=lambda key:(v[key],-rank[key]))]["color"] for v in votes]
    return owners, colors


def validate(data, audit, vector, seed, plan, extracted, surface, primitives, distance):
    fields = covers.resolve(vector,plan)
    expected = q1.expectations(plan,seed,textures.build,"tangents" in surface)
    stats = q1.validate(data,plan,audit,expected=expected)
    doc, read = decode(data)
    owners, colors = sources(plan,extracted,primitives,distance)
    require(owners == surface["faceParts"] == surface["face_parts"], "field attribution")
    require(audit["joins"] == surface["joins"], "join drift")
    src = surface["source_indices"]
    ids = surface["indices"]
    require([src[i] for i in ids] == extracted["indices"], "UV source")
    require(set(src)==set(range(len(colors))), "vertex roster")
    mesh, = doc["meshes"]
    prims = mesh["primitives"]
    attrs = prims[0]["attributes"]
    for semantic, rows, width in (
        ("POSITION", [extracted["positions"][i] for i in src], 3),
        ("COLOR_0", [colors[i] for i in src], 4),
        ("TEXCOORD_0",surface["uvs"],2),
        ("TANGENT",surface["tangents"],4),
    ):
        decoded = read(attrs[semantic],"VEC"+str(width))
        pack = struct.Struct("<"+str(width)+"f").pack
        require(len(decoded)==len(rows)==len(src) and
                all(pack(*x)==pack(*y) for x,y in zip(decoded,rows)), "vertex drift")
    profiles = {key:q1.token(field) for key,field in fields.items()}
    groups = {}
    for i, owner in enumerate(owners):
        groups.setdefault(profiles[owner],[]).append(i)
    order = [token for token in traits.COVERS if token in groups]
    require(len(order)==len(prims), "profile count")
    cursor = 0
    for prim,token in zip(prims,order):
        rows = read(prim["indices"],"SCALAR",(5125,))
        require(len(rows)==3*len(groups[token]), "profile size")
        for j,i in enumerate(groups[token]):
            require(audit["faceParts"][cursor] == owners[i] and
                    all(rows[3*j+k][0]==ids[3*i+k] for k in range(3)), "face drift")
            cursor += 1
    return dict(parts=len(fields), faces=cursor, maps=len(stats["textures"]),
                profiles=len(groups), copies=len(src)-len(colors))
