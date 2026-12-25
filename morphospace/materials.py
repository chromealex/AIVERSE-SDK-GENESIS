"""Stage 1. Pure organ/cover assignment, linear factors and in-memory glTF PBR."""
import math
from . import traits, covers as intent


# Dimensionless art controls, not measured surface constants. All are dielectrics.
# Roughness multiplies the linear G channel.
_PROFILE = {
    # cover       roughness
    "smooth":     0.54,
    "scales":     0.46,
    "fur":        0.96,
    "feathers":   0.76,
    "shell":      0.49,
    "cloth":      0.89,
    "bark":       0.94,
    "ribs":       0.66,
    "skin":       0.61,
    "leaf":       0.58,
    "chitin":     0.39,
    "mucous":     0.24,
}


def _require(ok, label):
    if not ok:
        raise ValueError("PBR: " + label)


def factors(cover):
    """Return a fresh material. Keep the existing linear COLOR_0 tint exactly once."""
    roughness = _PROFILE[traits.validate_cover(cover)]
    return {
        "baseColorFactor": [1.0, 1.0, 1.0, 1.0],
        "metallicFactor": 0.0, "roughnessFactor": roughness,
    }

def resolve(cover, role):
    """Refine the validated surface token without reading identifiers or colours."""
    traits.validate_cover(cover)
    _require(type(role) is str and role in intent.ANIMAL_ROLES + intent.PLANT_ROLES, "organ role")
    if role in ("leaf", "leaflet", "blade", "trap", "tooth", "pitcher", "lid"):
        return "leaf"
    if role == "feather":
        return "feathers"
    if role in ("sensor", "tentacle", "fin"):
        return "mucous"
    if role in ("beak", "horn", "spine", "antenna", "plate"):
        return "chitin"
    if cover == "smooth" and role in ("body", "neck", "head", "tail"):
        return "mucous"
    if cover == "shell" and role in intent.ANIMAL_ROLES:
        return "chitin"
    if cover == "cloth" and role in ("head", "neck", "digit"):
        return "skin"
    return cover


def _vector(v, n):
    return (isinstance(v, (list, tuple)) and len(v)==n and
            all(type(x) in (float,int) and math.isfinite(x) for x in v))


def _basis(surface):
    count = len(surface["positions"])
    uv = surface["uvs"]
    _require(count and len(uv)==count and all(_vector(x,2) for x in uv), "UVs")
    indices = surface["indices"]
    for i in range(0,len(indices),3):
        triangle = indices[i:i+3]
        _require(all(type(j) is int and 0<=j<count for j in triangle), "index")
        a,b,c = (uv[j] for j in triangle)
        area = (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
        _require(math.isfinite(area) and area!=0, "UV area")
    if "tangents" not in surface:
        return False
    ts, ns = surface["tangents"], surface["normals"]
    _require(len(ts)==len(ns)==count, "tangent coverage")
    for t,n in zip(ts,ns):
        _require(_vector(t,4) and _vector(n,3) and t[3] in (-1,1) and
                 abs(math.hypot(*t[:3])-1)<=1e-4 and abs(math.hypot(*n)-1)<=1e-4 and
                 abs(t[0]*n[0]+t[1]*n[1]+t[2]*n[2])<=1e-4, "tangent frame")
    return True


def _material(cover, seed, normal):
    from . import textures
    maps = textures.build(cover,seed)
    data = factors(cover)
    for channel in ("baseColor","metallicRoughness","normal"):
        if channel=="normal" and not normal:
            continue
        blob = maps[channel]
        _require(type(blob) is bytes and blob.startswith(b"\x89PNG\r\n\x1a\n") and
                 blob.endswith(b"IEND\xaeB\x60\x82"), "embedded payload")
        data[channel+"Texture"] = blob
    return data


def build(plan, surface, covers, seed):
    """C17 Q1/1. Material indices follow C18 order, face order stays intact."""
    traits.validate_seed(seed)
    try:
        parts = plan["parts"]
        ids = {p["id"] for p in parts}
        _require(len(ids)==len(parts) and ids and all(type(i) is str and i for i in ids)
                 and type(covers) is dict and ids==covers.keys(), "part coverage")
        for p in parts:
            binding = covers[p["id"]]
            _require(binding=={"cover":p["cover"],"role":p["role"]}, "stale assignment")
        tokens = {i:resolve(covers[i]["cover"],covers[i]["role"]) for i in ids}
        faces = surface["faceParts"]
        _require(len(faces)*3==len(surface["indices"]) and set(faces)==ids, "face coverage")
        normal = _basis(surface)
        used = set(tokens.values())
        order = [c for c in traits.COVERS if c in used]
        index = {c:j for j,c in enumerate(order)}
        return {"materials":[_material(c,seed,normal) for c in order],
                "faceMaterials":[index[tokens[i]] for i in faces]}
    except (TypeError, KeyError, OverflowError) as exc:
        raise ValueError("PBR: malformed binding") from exc
