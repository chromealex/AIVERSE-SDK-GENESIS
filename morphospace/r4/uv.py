"""R4 seam adapter for the welded output of mesh.finish.

GPU-TWIN: exempt — offline asset serialization, no simulation state.
"""
from math import hypot
from struct import error
from .. import uv as charts


def _check(test, reason):
    if not test:
        raise ValueError(reason)


def _rings(surface, n):
    # C18 loops run along the child. Every link needs its opposite
    # incidence on the declared parent in welded index space.
    wanted = {}
    for link in surface["joins"]:
        loop = link["loop"]
        child, parent = link["child"], link["parent"]
        _check(child != parent and len(loop) >= 3 and len(set(loop)) == len(loop)
               and all(type(i) is int and 0 <= i < n for i in loop), "invalid R4 ring")
        for i, b in enumerate(loop):
            a = loop[i-1]
            _check((a,b) not in wanted, "repeated R4 seam")
            wanted[a,b], wanted[b,a] = child, parent
    return wanted


def _rotate(surface, points):
    indices, owners = surface["indices"], surface["faceParts"]
    n = len(points)
    _check(owners and len(indices) == 3*len(owners), "R4 triangle count")
    _check(n and len(set(points)) == n, "expected exact R4 weld")
    wanted = _rings(surface, n)
    edges = {}
    rotations = bytearray()
    rotated = []
    for f, owner in enumerate(owners):
        tri = indices[3*f:3*f+3]
        _check(all(type(i) is int and 0 <= i < n for i in tri)
               and len(set(tri)) == 3, "invalid R4 triangle")
        for i, b in enumerate(tri):
            a = tri[i-1]
            key = min(a,b)*n + max(a,b)
            old = edges.get(key)
            if old is None:
                edges[key] = 2*f + int(a < b)
                continue
            _check(old >= 0 and old%2 != int(a < b), "R4 edge winding or multiplicity")
            edges[key] = -1
            other = owners[old//2]
            if owner != other:
                _check(wanted.pop((a,b), None) == owner and
                       wanted.pop((b,a), None) == other, "R4 seam ownership")
        # Choose a cyclic origin from packed geometry alone. Restore caller
        # corner order after using the common signed projection code.
        shift = min(range(3), key=lambda k: points[tri[k]])
        rotations.append(shift)
        rotated.extend(tri[shift:]+tri[:shift])
    _check(not wanted and all(v == -1 for v in edges.values()), "open R4 seam")
    return rotations, rotated


def _frame(out, points, normals):
    ids, src = out["indices"], out["source_indices"]
    uv, ts = out["uvs"], out["tangents"]
    for start in range(0, len(ids), 3):
        tri = ids[start:start+3]
        a,b,c = (uv[j] for j in tri)
        u,v = b[0]-a[0], b[1]-a[1]
        x,y = c[0]-a[0], c[1]-a[1]
        _check(u*y > x*v, "R4 UV orientation")
        p,q,r = (points[src[j]] for j in tri)
        d,e = charts._sub(q,p), charts._sub(r,p)
        du = tuple(y*h-v*k for h,k in zip(d,e))
        dv = tuple(u*k-x*h for h,k in zip(d,e))
        for j in tri:
            n,t = normals[src[j]], ts[j]
            _check(t[3] == 1 and abs(hypot(*t[:3])-1) <= 1e-4 and
                   abs(charts._dot(n,t)) <= 1e-4 and charts._dot(t,du) > 0 and
                   charts._dot(charts._cross(n,t[:3]),dv) > 0,
                   "invalid packed R4 tangent")


def build(plan, surface):
    """Split only chart vertices. Preserve all original corner and face addresses."""
    try:
        points = list(map(charts._xyz, surface["positions"]))
        normals = list(map(charts._xyz, surface["normals"]))
        names = [p["id"] for p in plan["parts"]]
        _check(len(names) == len(set(names)) and set(names) == set(surface["faceParts"]),
               "R4 part coverage")
        rotations, rotated = _rotate(surface, points)
        result = charts.build(plan, dict(surface, indices=rotated))
        ids = result["indices"]
        for f, shift in enumerate(rotations):
            if shift:
                tri = ids[3*f:3*f+3]
                ids[3*f:3*f+3] = tri[-shift:]+tri[:-shift]
        src = result["source_indices"]
        _check(all(src[j] == i for j,i in zip(ids,surface["indices"],strict=True)),
               "R4 weld drift")
        _frame(result, points, normals)
        return result
    except (KeyError, TypeError, IndexError, OverflowError, error) as exc:
        raise ValueError("invalid R4 UV input") from exc


def check_skin(surface, skin):
    """Compare every copy against the first index at its packed position."""
    try:
        src = surface["source_indices"]
        rows = (surface["positions"], surface["normals"], surface["colors"],
                skin["weights"], skin["joints"])
        _check(src and all(len(row) == len(src) for row in rows), "R4 seam rows")
        roots = {}
        for j,i in enumerate(src):
            p = charts._xyz(rows[0][j])
            _check(type(i) is int and roots.setdefault(p,j) == i, "R4 source mismatch")
            if i != j:
                _check(all(row[j] == row[i] for row in rows), "R4 seam mismatch")
        return len(src)-len(roots)
    except (KeyError, TypeError, IndexError, OverflowError, error) as exc:
        raise ValueError("invalid R4 skin input") from exc
