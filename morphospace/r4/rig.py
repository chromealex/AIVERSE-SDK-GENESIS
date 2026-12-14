"""R4 skin on welded sources after UV splitting. Coordinates in metres.

GPU-TWIN: exempt — offline asset serialization.
"""
from .. import rig as base


def _junction(point, trees):
    """Equal owner budgets, independent of tessellation and UV multiplicity."""
    n = len(trees)
    if n > 4:
        raise ValueError("more owners than joint slots")
    items = []
    for tree in trees:
        _, _, t, seg = base._nearest(point, tree)[0]
        a, b = seg[7:9]
        if n == 2:
            items.extend([((1-t)/2, a), (t/2, b)])
        else:
            items.append((1/n, a if t <= .5 else b))
    items.sort(key=lambda pair: (-pair[0], pair[1]))
    scale = 1 << 23
    tail = [round(w * scale) for w, _ in items[1:]]
    joints, weights = [0]*4, [0.]*4
    for i, (q, (_, j)) in enumerate(zip([scale-sum(tail), *tail], items)):
        if q:
            joints[i], weights[i] = j, q/scale
    return joints, weights


def _owners(surface, parts, src, count):
    faces, indices = surface["faceParts"], surface["indices"]
    if (len(indices) != 3*len(faces) or set(faces) != parts.keys()
            or surface.get("face_parts", faces) != faces):
        raise ValueError("inconsistent R4 face map")
    declared, edges = {}, {}
    for link in surface["joins"]:
        a, b, loop = link["child"], link["parent"], link["loop"]
        if (a == b or a not in parts or b not in parts or
                not (parts[a] == b or parts[a] is parts[b] is None) or
                len(loop) < 3 or len(set(loop)) != len(loop) or
                any(type(i) is not int or not 0 <= i < count for i in loop)):
            raise ValueError("invalid R4 joint boundary")
        for k, i in enumerate(loop):
            j = loop[k-1]
            if (i, j) in edges:
                raise ValueError("duplicate R4 joint edge")
            edges[j, i], edges[i, j] = a, b
            declared.setdefault(i, set()).update((a, b))

    # C18 and mesh.finish own manifold checks. Confirm the directed seam
    # incidence survives the UV remap, including both sides of each edge.
    used = bytearray(len(src))
    groups = [()] * count
    for f, name in enumerate(faces):
        tri = []
        for v in indices[3*f:3*f+3]:
            if type(v) is not int or not 0 <= v < len(src):
                raise ValueError("invalid R4 vertex")
            used[v] = 1
            i = src[v]
            tri.append(i)
            if name not in groups[i]:
                groups[i] += (name,)
        if len(set(tri)) != 3:
            raise ValueError("collapsed R4 triangle")
        for k, i in enumerate(tri):
            if edges.pop((tri[k-1], i), name) != name:
                raise ValueError("reversed R4 joint boundary")
    if edges or not all(used):
        raise ValueError("missing R4 incidence")
    for i, group in enumerate(groups):
        if (len(group) > 1 or i in declared) and set(group) != declared.get(i):
            raise ValueError("unmapped R4 joint")
    return groups


def build(plan, surface):
    """Return glb.export skin for C23. Preserve the plan's joint palette."""
    try:
        parts = plan["parts"]
        segments = {}
        bones, _ = base._skeleton(parts, segments)
        trees = {name: base._tree(chain) for name, chain in segments.items()}
        src, points = surface["source_indices"], surface["positions"]
        if not src or not parts or len(src) != len(points):
            raise ValueError("invalid R4 source table")
        roots = {}
        for v, s in enumerate(src):
            p = base._f32(base._vec(points[v]))
            if type(s) is not int or roots.setdefault(p, v) != s or s >= len(roots):
                raise ValueError("inconsistent R4 source")
        parents = {p["id"]: p["parent"] for p in parts}
        groups = _owners(surface, parents, src, len(roots))
        joints, weights = [], []
        for p, group in zip(roots, groups, strict=True):
            if len(group) == 1:
                j, w = base._skin(p, trees[group[0]])
            else:
                j, w = _junction(p, [trees[name] for name in group])
            joints.append(j)
            weights.append(w)
        for s in src[len(roots):]:
            joints.append(joints[s][:])
            weights.append(weights[s][:])
        return dict(bones=bones, joints=joints, weights=weights)
    except (KeyError, TypeError, IndexError, OverflowError) as exc:
        raise ValueError("invalid R4 skin input") from exc
