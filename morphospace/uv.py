"""Signed box charts for repeating tiles on the final indexed surface.

GPU-TWIN: exempt — offline asset serialization, no simulation state.
"""
from math import frexp, hypot, isfinite
from struct import Struct, error

_F = Struct("<f")


def _f(x):
    y = _F.unpack(_F.pack(x))[0]
    if not isfinite(y):
        raise ValueError("nonfinite float32")
    return y


def _xyz(p):
    if len(p) != 3:
        raise ValueError("expected xyz")
    return tuple(map(_f, p))


def _cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def _dot(a, b):
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]


def _sub(a, b):
    return a[0]-b[0], a[1]-b[1], a[2]-b[2]


def _unit(a):
    s = hypot(*a)
    if not s:
        raise ValueError("degenerate frame")
    return tuple(x/s for x in a)


def _area(a, b, c):
    return (b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1])


def _chart(points, ns, scale, face):
    a, b, c = points
    d, e = _sub(b, a), _sub(c, a)
    normal = _unit(_cross(d, e))
    if any(_dot(n, normal) <= 0 for n in ns):
        raise ValueError(f"face {face} has back-facing corner normal")
    # Prefer the largest projected area with compatible vertex frames.
    for k in sorted(range(3), key=lambda i: -abs(normal[i])):
        sign = 1 if normal[k] > 0 else -1
        if not normal[k] or any(sign*n[k] <= 0 for n in ns):
            continue
        i, j = (k+1)%3, (k+2)%3
        coords = [(_f(sign*p[i]*scale), _f(p[j]*scale)) for p in points]
        if _area(*coords) <= 0:
            continue
        v = (j == 0, j == 1, j == 2)
        u = tuple(sign if m == i else 0 for m in range(3))
        du, dv = _cross(v, normal), _cross(normal, u)
        # Reject charts whose derivatives turn against a smooth corner.
        for n in ns:
            t = tuple(map(_f, _unit(_cross(v, n))))
            if _dot(t, du) <= 1e-7 or _dot(_cross(n, t), dv) <= 1e-7:
                break
        else:
            return (k, sign), coords, v
    # No common signed chart, or a projected edge vanished in float32.
    # A local planar chart uses its own origin and the exact face frame.
    u = _unit(d)
    v = _cross(normal, u)
    coords = [(0., 0.), (_f(hypot(*d)*scale), 0.),
              (_f(_dot(e, u)*scale), _f(_dot(e, v)*scale))]
    if _area(*coords) <= 0:
        raise ValueError(f"face {face} has collapsed UV")
    return (3, face), coords, v


def _build(surface):
    pos = [_xyz(p) for p in surface["positions"]]
    ns = [_xyz(n) for n in surface["normals"]]
    size = len(pos)
    ids = surface["indices"]
    if not ids or len(ids)%3 or len(ns) != size or len(surface["colors"]) != size:
        raise ValueError("surface cardinality")
    if "faceParts" in surface and len(surface["faceParts"]) != len(ids)//3:
        raise ValueError("face ownership cardinality")
    if any(abs(hypot(*n)-1) > 1e-4 for n in ns):
        raise ValueError("normal length")
    span = max(max(row)-min(row) for row in zip(*pos))
    if not span:
        raise ValueError("zero extent")
    # Power-of-two repeat scale preserves binary coordinate differences.
    scale = 2.**(4-frexp(span)[1])
    sources = list(range(size))
    uv, tangents, indices = [None]*size, [None]*size, []
    copies = {}
    for start in range(0, len(ids), 3):
        tri = ids[start:start+3]
        if any(type(i) is not int or not 0 <= i < size for i in tri):
            raise ValueError("invalid index")
        chart, coords, v = _chart([pos[i] for i in tri], [ns[i] for i in tri],
                                  scale, start//3)
        for i, t in zip(tri, coords):
            key = i, chart
            if key not in copies:
                k = i
                if uv[i] is not None:
                    k = len(sources)
                    sources.append(i)
                    uv.append(None)
                    tangents.append(None)
                copies[key] = k
                uv[k] = list(t)
                # Constant V isoline on the smooth tangent plane, oriented +U.
                tangents[k] = [*map(_f, _unit(_cross(v, ns[i]))), 1.]
            indices.append(copies[key])
    if None in uv:
        raise ValueError("unused vertex")
    result = dict(surface, indices=indices, uvs=uv, tangents=tangents,
                  source_indices=sources)
    for field in ("positions", "normals", "colors"):
        result[field] = [surface[field][i] for i in sources]
    return result


def build(plan, surface):
    """C17 Q1/1. Pure. Retain the original indices as first seam copies."""
    try:
        return _build(surface)
    except (KeyError, TypeError, IndexError, OverflowError, error) as exc:
        raise ValueError("invalid UV input") from exc
