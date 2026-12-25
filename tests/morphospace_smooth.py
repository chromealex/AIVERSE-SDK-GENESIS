"""Q1 bind-pose smoothness on decoded indexed triangles, Python 3.10+.

GPU-TWIN: exempt — offline test of final serialized data, no engine state.
"""
from array import array
from itertools import combinations
from math import atan2, cos, degrees, hypot, isfinite, radians


def _check(ok, message):
    if not ok:
        raise ValueError(message)


def _minus(a, b):
    return a[0]-b[0], a[1]-b[1], a[2]-b[2]


def _cross(a, b):
    return a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]


def _angle(a, b):
    return degrees(atan2(hypot(*_cross(a, b)), a[0]*b[0]+a[1]*b[1]+a[2]*b[2]))


def _unit(a):
    s = hypot(*a)
    _check(s > 0 and isfinite(s), "undefined direction")
    return a[0]/s, a[1]/s, a[2]/s


def _root(parent, i):
    while parent[i] != i:
        parent[i] = parent[parent[i]]
        i = parent[i]
    return i


def _join(parent, i, j):
    a, b = _root(parent, i), _root(parent, j)
    parent[max(a, b)] = min(a, b)


def _next(i):
    return i-2 if i % 3 == 2 else i+1


def _stairs(patches, areas, links):
    # A central B-C edge needs only one other neighbour on each side.
    # Their different unsigned axis classes guarantee four distinct patches.
    sums = {}
    for i, a in enumerate(areas):
        p = _root(patches, i)
        v = sums.setdefault(p, [0., 0., 0.])
        for k in range(3):
            v[k] += a[k]
    axes = {}
    for p, v in sums.items():
        n = _unit(v)
        k = max(range(3), key=lambda j: abs(n[j]))
        if abs(n[k]) >= cos(radians(2)):
            axes[p] = k
    neighbours = {}
    for i in range(0, len(links), 2):
        a, b = patches[links[i]], patches[links[i+1]]
        if a in axes and b in axes and axes[a] != axes[b]:
            for x, y in ((a, b), (b, a)):
                neighbours.setdefault((x, axes[y]), set()).add(y)
    for (b, axis), options in neighbours.items():
        if len(options) < 2:
            continue
        for c in sorted(options):
            others = neighbours[c, axes[b]]
            if len(others) >= 2:
                return len(sums), [min(options-{c}), b, c, min(others-{b})]
    return len(sums), []


def _fans(points, normals, faces, fans, units):
    sums, copies = {}, {}
    for i, face in enumerate(faces):
        for j, index in enumerate(face):
            f = _root(fans, 3*i+j)
            copies.setdefault(f, set()).add(index)
            a = points[index]
            weight = _angle(_minus(points[face[j-1]], a), _minus(points[face[j-2]], a))
            total = sums.setdefault(f, [0., 0., 0.])
            for k in range(3):
                total[k] += weight*units[i][k]
    worst = seam = 0.
    bad = splits = pairs = 0
    for f, ids in copies.items():
        target = _unit(sums[f])
        for i in ids:
            d = _angle(target, normals[i])
            worst = max(worst, d)
            bad += d > 5
        for i, j in combinations(ids, 2):
            d = _angle(normals[i], normals[j])
            pairs += 1
            seam = max(seam, d)
            splits += d > .1
    return dict(max_normal_deg=worst, max_seam_deg=seam, bad_normals=bad,
                bad_seams=splits, seam_pairs=pairs, fans=len(sums))


def _measure(points, normals, faces, sharp):
    n = len(points)
    _check(n and len(normals) == n and len(faces), "empty or mismatched arrays")
    weld, ids = [], {}
    bad_lengths = 0
    for p, v in zip(points, normals):
        _check(len(p) == len(v) == 3 and all(isfinite(x) for x in (*p, *v)), "invalid xyz")
        weld.append(ids.setdefault(tuple(p), len(ids)))
        bad_lengths += abs(hypot(*v)-1) > 1e-4
    physical = len(ids)
    del ids

    def vertex(i):
        _check(type(i) is int and 0 <= i < n, "invalid index")
        return weld[i]

    hard = set()
    for i, j in sharp:
        a, b = sorted((vertex(i), vertex(j)))
        key = a*physical+b
        _check(a != b and key not in hard, "invalid sharp edge")
        hard.add(key)

    fans = array("I", range(3*len(faces)))
    patches = array("I", range(len(faces)))
    links = array("I")
    edges, areas, units, angles = {}, [], [], []
    used = bytearray(n)
    sharp_count = 0
    for i, face in enumerate(faces):
        _check(len(face) == 3, "triangle required")
        corners = [vertex(j) for j in face]
        x, y, z = (points[j] for j in face)
        area = _cross(_minus(y, x), _minus(z, x))
        areas.append(area)
        units.append(_unit(area))
        for j, a in enumerate(corners):
            used[face[j]] = 1
            b = corners[(j+1) % 3]
            key = min(a, b)*physical+max(a, b)
            c = 3*i+j
            if key not in edges:
                edges[key] = c
                continue
            other = edges[key]
            _check(other >= 0, "nonmanifold edge")
            edges[key] = -1
            h = other//3
            _check(weld[faces[h][other % 3]] == b, "winding")
            if key in hard:
                sharp_count += 1
                continue
            _join(fans, c, _next(other))
            _join(fans, _next(c), other)
            d = _angle(units[i], units[h])
            angles.append(d)
            if d <= .1:
                _join(patches, i, h)
            else:
                links.extend((i, h))
    _check(all(used), "unused vertex")
    _check(all(c == -1 for c in edges.values()), "open edge")
    _check(sharp_count == len(hard), "unknown sharp edge")
    del edges
    count, stairs = _stairs(patches, areas, links)
    del areas, links, patches
    stats = _fans(points, normals, faces, fans, units)
    angles.sort()
    above = sum(d > 30 for d in angles)
    errors = [name for name, value in (("face_angle", above), ("staircase", stairs),
              ("normal_length", bad_lengths), ("fan_normal", stats["bad_normals"]),
              ("seam_normal", stats["bad_seams"])) if value]
    return dict(stats, ok=not errors, errors=errors, patches=count, staircase=stairs,
                max_deg=angles[-1] if angles else None,
                p95_deg=angles[(95*len(angles)-1)//100] if angles else None,
                above_30=above, smooth_edges=len(angles), sharp_edges=sharp_count,
                bad_lengths=bad_lengths, welded_vertices=physical)


def measure(points, normals, faces, sharp=()):
    try:
        return _measure(points, normals, faces, sharp)
    except (IndexError, TypeError, KeyError, OverflowError) as exc:
        raise ValueError("invalid smoothness input") from exc


def measure_glb(data):
    """Use C24's decoder. The baseline revision only exposes accessor reads."""
    if __package__:
        from . import morphospace_geometry as geometry
    else:
        import morphospace_geometry as geometry
    if hasattr(geometry, "decoded"):
        d = geometry.decoded(data)
        return measure(d["positions"], d["normals"], d["faces"])
    doc, read = geometry.decode(data)
    points, normals, faces, offsets = [], [], [], {}
    for ni, node in enumerate(doc["nodes"]):
        if "mesh" not in node:
            continue
        _check(not set(node).intersection(("matrix", "scale", "rotation", "translation")),
               "expected identity mesh")
        for prim in doc["meshes"][node["mesh"]]["primitives"]:
            _check(prim.get("mode", 4) == 4 and "targets" not in prim, "triangle mode")
            attrs = prim["attributes"]
            pos, ns = attrs["POSITION"], attrs["NORMAL"]
            key = ni, pos, ns
            if key not in offsets:
                xyz = read(pos, "VEC3")
                nv = read(ns, "VEC3")
                _check(len(nv) == len(xyz), "normal count")
                offsets[key] = len(points), len(xyz)
                points.extend(xyz)
                normals.extend(nv)
            base, size = offsets[key]
            indices = read(prim["indices"], "SCALAR", (5121, 5123, 5125))
            _check(len(indices) % 3 == 0 and all(0 <= i < size for i, in indices), "indices")
            it = iter(indices)
            faces.extend((base+a, base+b, base+c) for (a,), (b,), (c,) in zip(it, it, it))
    return measure(points, normals, faces)


def validate(data, plan, audit, sharp=()):
    """C17 byte entry or C24 decoded-array entry (points, normals, faces)."""
    if isinstance(data, (bytes, bytearray)):
        import hashlib
        import json
        try:
            packed = json.dumps(plan, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()
            _check(audit["schema"] == "ms10q/1" and
                   audit["sha256"] == hashlib.sha256(data).hexdigest() and
                   audit["planSha256"] == hashlib.sha256(packed).hexdigest(), "audit binding")
            _check(audit["sharpEdges"] == [] and not sharp, "unverified sharp edges")
            report = measure_glb(data)
        except (IndexError, TypeError, KeyError, OverflowError) as exc:
            raise ValueError("invalid Q1 input") from exc
    else:
        report = measure(data, plan, audit, sharp)
    if not report["ok"]:
        raise ValueError("smoothness " + ", ".join(report["errors"]))
    return report
