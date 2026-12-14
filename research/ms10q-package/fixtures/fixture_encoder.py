"""Stage 1 bind pose. Standard-library port of fauna_mesh.encode and bake.pack."""
import json
import math
import struct


def _require(ok, label):
    if not ok:
        raise ValueError(label)


def _vector(v, n, label):
    _require(isinstance(v, (list, tuple)) and len(v) == n and all(
        type(x) in (float, int) and abs(x) <= 3.402823466e38 for x in v), label)
    return v


def _encode(surface, skin):
    data = bytearray()
    views, accessors = [], []

    def attribute(rows, kind, component, target=None, bounds=False):
        width = {"SCALAR": 1, "VEC3": 3, "VEC4": 4, "MAT4": 16}[kind]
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
        _require(abs(math.hypot(*_vector(n, 3, "normal")) - 1) <= 1e-5, "normal length")
        _require(all(0 <= v <= 1 for v in _vector(c, 4, "color")), "color range")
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
    primitive = dict(attributes=attrs, material=0, indices=attribute(idx, "SCALAR", 5125, 34963))
    doc = dict(asset=dict(version="2.0"), scene=0, scenes=[dict(nodes=[0, 1])],
               nodes=nodes, skins=[dict(skeleton=1, joints=list(range(1, len(nodes))),
                                       inverseBindMatrices=bind)],
               materials=[dict(pbrMetallicRoughness=dict(metallicFactor=0, roughnessFactor=.8))],
               meshes=[dict(primitives=[primitive])], accessors=accessors,
               bufferViews=views, buffers=[dict(byteLength=len(data))])
    text = json.dumps(doc, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()
    text += b" " * (-len(text) % 4)
    data.extend(bytes(-len(data) % 4))
    return (struct.pack("<4s4I", b"glTF", 2, 28+len(text)+len(data), len(text), 0x4E4F534A)
            + text + struct.pack("<2I", len(data), 0x004E4942) + data)


def export(surface, skin):
    """Emit a single indexed primitive. Geometry validation remains with C24."""
    try:
        return _encode(surface, skin)
    except (KeyError, TypeError, IndexError, OverflowError, struct.error) as error:
        raise ValueError("invalid surface or skin") from error
