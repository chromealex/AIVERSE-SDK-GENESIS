"""Q1 bind pose and embedded metallic-roughness materials. Standard-library port of fauna_mesh.encode and bake.pack."""
import json
import math
import struct
import zlib


def _require(ok, label):
    if not ok:
        raise ValueError(label)


def _vector(v, n, label):
    _require(isinstance(v, (list, tuple)) and len(v) == n and all(
        type(x) in (float, int) and abs(x) <= 3.402823466e38 for x in v), label)
    return v


def _groups(pbr):
    _require(type(pbr) is dict and isinstance(pbr.get("materials"), list)
             and isinstance(pbr.get("faceMaterials"), list), "material table")
    groups = [[] for _ in pbr["materials"]]
    for i, material in enumerate(pbr["faceMaterials"]):
        _require(type(material) is int and 0 <= material < len(groups), "face material")
        groups[material].append(i)
    _require(groups and all(groups), "empty material group")
    return groups


def face_order(pbr):
    """Gather C17 faceParts and faceMaterials through these original face indices."""
    return [i for group in _groups(pbr) for i in group]


def _png(blob):
    # C3 emits embedded RGB8. Reject metadata, broken chunks and trailing bytes.
    _require(type(blob) is bytes and blob.startswith(b"\x89PNG\r\n\x1a\n"), "embedded PNG")
    offset = 8
    payload = False
    while offset + 12 <= len(blob):
        length, tag = struct.unpack_from(">I4s", blob, offset)
        end = offset + 8 + length
        _require(end+4 <= len(blob) and zlib.crc32(blob[offset+4:end]) ==
                 struct.unpack_from(">I", blob, end)[0], "PNG checksum")
        if offset == 8:
            _require(tag == b"IHDR" and length == 13, "PNG header")
            width, height, depth, kind, comp, filt, interlace = struct.unpack_from(">IIBBBBB", blob, 16)
            _require(width and height and depth == 8 and kind in (2, 6)
                     and not (comp or filt or interlace), "PNG format")
        elif tag == b"IEND":
            _require(not length and end+4 == len(blob) and payload, "PNG end")
            return
        else:
            _require(tag == b"IDAT", "unsupported PNG chunk")
            payload |= length > 0
        offset = end + 4
    raise ValueError("truncated PNG")


def _materials(specs, data, views, has_tangents):
    images, textures, materials, cache = [], [], [], {}

    def texture(semantic, blob):
        _require(type(blob) is bytes, "embedded texture bytes required")
        key = (semantic, blob)
        if key not in cache:
            _png(blob)
            cache[key] = len(textures)
            data.extend(bytes(-len(data) % 4))
            images.append(dict(bufferView=len(views), mimeType="image/png"))
            views.append(dict(buffer=0, byteOffset=len(data), byteLength=len(blob)))
            data.extend(blob)
            textures.append(dict(source=len(images)-1))
        return dict(index=cache[key])

    for spec in specs:
        _require(type(spec) is dict and not spec.keys() - {
            "baseColorFactor", "metallicFactor", "roughnessFactor",
            "baseColorTexture", "metallicRoughnessTexture", "normalTexture"}, "material fields")
        base = _vector(spec["baseColorFactor"], 4, "base color")
        metal, rough = spec["metallicFactor"], spec["roughnessFactor"]
        _require(all(type(x) in (float,int) and 0 <= x <= 1 for x in (*base,metal,rough))
                 and base[3] == 1, "opaque PBR factors")
        p = dict(baseColorFactor=list(map(float,base)), metallicFactor=float(metal),
                 roughnessFactor=float(rough), baseColorTexture=texture("srgb", spec["baseColorTexture"]),
                 metallicRoughnessTexture=texture("mr", spec["metallicRoughnessTexture"]))
        material = dict(pbrMetallicRoughness=p, alphaMode="OPAQUE")
        _require(("normalTexture" in spec) == has_tangents, "normal map and tangent basis")
        if has_tangents:
            material["normalTexture"] = texture("normal", spec["normalTexture"])
        materials.append(material)
    return materials, images, textures


def _encode(surface, skin, pbr):
    data = bytearray()
    views, accessors = [], []

    def attribute(rows, kind, component, target=None, bounds=False):
        width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[kind]
        codec = struct.Struct("<" + str(width) + {5126: "f", 5123: "H", 5125: "I"}[component])
        data.extend(bytes(-len(data) % 4))
        start = len(data)
        view = dict(buffer=0, byteOffset=start, byteLength=len(rows)*codec.size)
        if target:
            view["target"] = target
        acc = dict(bufferView=len(views), componentType=component, type=kind, count=len(rows))
        for row in rows:
            data.extend(codec.pack(row) if width == 1 else codec.pack(*row))
        if bounds:
            columns = list(zip(*codec.iter_unpack(memoryview(data)[start:])))
            acc.update(min=list(map(min, columns)), max=list(map(max, columns)))
        views.append(view)
        accessors.append(acc)
        return len(accessors) - 1

    nodes = [dict(mesh=0, skin=0)]
    bones = skin["bones"]
    _require(1 <= len(bones) <= 65536, "bone count")
    matrices, pivots = [], []
    for i, bone in enumerate(bones):
        parent = bone["parent"]
        _require(type(parent) is int and (parent == -1 if i == 0 else 0 <= parent < i),
                 "parent order")
        xyz = _vector(bone["translation"], 3, "translation")
        if i:
            nodes[parent+1].setdefault("children", []).append(i+1)
        nodes.append(dict(translation=list(map(float, xyz))))
        origin = pivots[parent] if i else (0., 0., 0.)
        pivot = [x+y for x, y in zip(origin, xyz)]
        pivots.append(pivot)
        matrix = _vector(bone["inverseBind"], 16, "inverse bind")
        expected = [1,0,0,0, 0,1,0,0, 0,0,1,0, *(-v for v in pivot), 1]
        _require(all(math.isclose(x, y, abs_tol=1e-5, rel_tol=1e-6)
                     for x, y in zip(matrix, expected)), "bind pose")
        matrices.append(matrix)
    bind = attribute(matrices, "MAT4", 5126)
    pos, normals, colors = (surface[k] for k in ("positions", "normals", "colors"))
    joints, weights = skin["joints"], skin["weights"]
    count = len(pos)
    _require(count >= 3 and all(len(r) == count for r in (normals, colors, joints, weights)),
             "attribute lengths")
    for p, n, c, j, w in zip(pos, normals, colors, joints, weights):
        _vector(p, 3, "position")
        _require(abs(math.hypot(*_vector(n, 3, "normal")) - 1) <= 1e-4, "normal length")
        _require(all(0 <= v <= 1 for v in _vector(c, 4, "color")) and c[3] == 1, "opaque color")
        _require(len(j) == 4 and all(type(x) is int and 0 <= x < len(bones) for x in j),
                 "joint index")
        _require(all(0 <= x <= 1 for x in _vector(w, 4, "weights"))
                 and abs(sum(w) - 1) <= 1e-5, "weight sum")
    idx = surface["indices"]
    _require(len(idx) and len(idx) % 3 == 0 and
             all(type(x) is int and 0 <= x < count for x in idx), "index range")
    attrs = dict(POSITION=attribute(pos, "VEC3", 5126, 34962, True),
                 NORMAL=attribute(normals, "VEC3", 5126, 34962),
                 COLOR_0=attribute(colors, "VEC4", 5126, 34962),
                 JOINTS_0=attribute(joints, "VEC4", 5123, 34962),
                 WEIGHTS_0=attribute(weights, "VEC4", 5126, 34962))
    uvs = surface["uvs"]
    tangents = surface.get("tangents")
    _require(len(uvs) == count and (tangents is None or len(tangents) == count), "UV lengths")
    copies = {}
    for i, point in enumerate(pos):
        _vector(uvs[i], 2, "UV")
        if tangents is not None:
            x,y,z,w = _vector(tangents[i], 4, "tangent")
            _require(w in (-1,1) and abs(math.hypot(x,y,z)-1) <= 1e-4 and
                     abs(sum(a*b for a,b in zip(normals[i],(x,y,z)))) <= 1e-4, "tangent frame")
        key = struct.unpack("<3f", struct.pack("<3f", *point))
        first = copies.setdefault(key, i)
        if first != i:
            _require(tuple(joints[first]) == tuple(joints[i]) and
                     struct.pack("<4f", *weights[first]) == struct.pack("<4f", *weights[i]),
                     "skin seam")
    groups = _groups(pbr)
    _require(len(pbr["faceMaterials"])*3 == len(idx) == len(surface["faceParts"])*3,
             "face provenance")
    _require(all(type(part) is str and part for part in surface["faceParts"]), "part ID")
    ownership = {}
    for part, material in zip(surface["faceParts"], pbr["faceMaterials"]):
        _require(ownership.setdefault(part, material) == material, "inconsistent part material")
    attrs["TEXCOORD_0"] = attribute(uvs, "VEC2", 5126, 34962)
    if tangents is not None:
        attrs["TANGENT"] = attribute(tangents, "VEC4", 5126, 34962)
    primitives = []
    for material, group in enumerate(groups):
        indices = [idx[3*face+j] for face in group for j in range(3)]
        primitives.append(dict(attributes=attrs, material=material,
                               indices=attribute(indices, "SCALAR", 5125, 34963)))
    materials, images, textures = _materials(pbr["materials"], data, views, tangents is not None)
    doc = dict(asset=dict(version="2.0"), scene=0, scenes=[dict(nodes=[0, 1])],
               nodes=nodes, skins=[dict(skeleton=1, joints=list(range(1, len(nodes))),
                                       inverseBindMatrices=bind)],
               materials=materials, images=images, textures=textures,
               meshes=[dict(primitives=primitives)], accessors=accessors,
               bufferViews=views, buffers=[dict(byteLength=len(data))])
    text = json.dumps(doc, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()
    text += b" " * (-len(text) % 4)
    data.extend(bytes(-len(data) % 4))
    return (struct.pack("<4s4I", b"glTF", 2, 28+len(text)+len(data), len(text), 0x4E4F534A)
            + text + struct.pack("<2I", len(data), 0x004E4942) + data)


def export(surface, skin, pbr=None):
    """Emit Q1 indexed primitives with one shared vertex table. Geometry validation remains with C24."""
    try:
        return _encode(surface, skin, pbr)
    except (KeyError, TypeError, IndexError, OverflowError, struct.error) as error:
        raise ValueError("invalid surface, skin or material") from error
