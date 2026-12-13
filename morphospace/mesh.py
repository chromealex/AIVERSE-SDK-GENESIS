"""Indexed surface of a union of tapered elliptical sweeps (stage 1).

GPU-TWIN: exempt — offline asset serialization from one immutable snapshot.
"""
from bisect import bisect_right
from itertools import product
from math import ceil, floor, hypot
from struct import Struct


def _sub(a, b):
    return a[0]-b[0], a[1]-b[1], a[2]-b[2]


def _cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def _unit(a):
    s = hypot(*a)
    if not s:
        raise ValueError("zero direction")
    return tuple(x/s for x in a)


def _vector(v, n, low, high):
    if (not isinstance(v, list) or len(v) != n or
            any(type(x) not in (int, float) or not low <= x <= high for x in v)):
        raise ValueError("invalid vector")
    return tuple(v)


def _segments(plan):
    seen = set()
    if not isinstance(plan, dict) or not isinstance(plan.get("parts"), list) or not plan["parts"]:
        raise ValueError("expected nonempty Plan")
    for p in plan["parts"]:
        if not isinstance(p, dict) or not {"id", "points", "parent", "radii", "color"} <= p.keys():
            raise ValueError("missing part data")
        name, parent = p["id"], p["parent"]
        if (not isinstance(name, str) or not name or name in seen or
                parent is not None and (not isinstance(parent, str) or parent not in seen)):
            raise ValueError("part hierarchy")
        seen.add(name)
        color = _vector(p["color"], 4, 0, 1)
        up = _unit(_vector(p.get("up", [1, 0, 0]), 3, -1e9, 1e9))
        if (not isinstance(p["points"], list) or not isinstance(p["radii"], list)
                or len(p["points"]) < 2 or len(p["points"]) != len(p["radii"])):
            raise ValueError("station count")
        points = [_vector(a, 3, -1e9, 1e9) for a in p["points"]]
        radii = [_vector(r, 2, 0, 1e9) for r in p["radii"]]
        if any(min(r) <= 0 for r in radii):
            raise ValueError("nonpositive radius")
        for a, b, r, s in zip(points, points[1:], radii, radii[1:]):
            w = _unit(_sub(b, a))
            v = _cross(w, up)
            if hypot(*v) < .1:
                v = _cross(w, (0, 0, 1) if abs(w[2]) < .9 else (0, 1, 0))
            v = _unit(v)
            yield a, b, r, s, color, _cross(v, w), v, w


def _raster(segments):
    # Work in grid units. A radius >= sqrt(3)/2 includes a nearest
    # lattice point along the whole axis even for oblique hairlines.
    lo = [min(min(a[i], b[i]) for a, b, *_ in segments) for i in range(3)]
    hi = [max(max(a[i], b[i]) for a, b, *_ in segments) for i in range(3)]
    origin = [(x+y)/2 for x, y in zip(lo, hi)]
    step = max(*_sub(hi, lo), 2*max(max(*r, *s) for _, _, r, s, *_ in segments))/44
    if step < 1e-12 or max(map(abs, origin)) > 1e5*step:
        raise ValueError("insufficient float32 resolution")
    field = {}
    for a, b, r, s, color, u, v, w in segments:
        length = hypot(*_sub(b, a))/step
        a, b = ([x/step for x in _sub(p, origin)] for p in (a, b))
        rx, ry, sx, sy = [max(.95, t/step) for t in (*r, *s)]
        # Bound each slab by the projection of the two end ellipsoids.
        bounds = []
        for i in range(3):
            ra = hypot(rx*u[i], ry*v[i], min(rx, ry)*w[i])
            rb = hypot(sx*u[i], sy*v[i], min(sx, sy)*w[i])
            bounds.append(range(ceil(min(a[i]-ra, b[i]-rb)), floor(max(a[i]+ra, b[i]+rb))+1))
        for i, j, k in product(*bounds):
            x, y, z = i-a[0], j-a[1], k-a[2]
            h = x*w[0]+y*w[1]+z*w[2]
            t = min(1., max(0., h/length))
            m, n = rx+(sx-rx)*t, ry+(sy-ry)*t
            d = ((x*u[0]+y*u[1]+z*u[2])/m)**2 + ((x*v[0]+y*v[1]+z*v[2])/n)**2
            d += ((h-length*t)/min(m, n))**2
            if d <= 1 and d < field.get((i, j, k), (2,))[0]:
                field[i, j, k] = d, color
    _solid(field)
    return origin, step, field


def _solid(field):
    """Fill sealed voids before meshing, without closing through holes.

    The face trace joins diagonal empty samples, but opposite empty
    corners alone are isolated. Flood the 18-neighbour complement using
    runs parallel to X. Only runs bounded at both ends can be interior.
    """
    rows = {}
    for x, y, z in field:
        rows.setdefault((y, z), []).append(x)
    gaps = set()
    for (y, z), xs in rows.items():
        xs.sort()
        for a, b in zip(xs, xs[1:]):
            if b > a+1:
                gaps.add((a+1, b-1, y, z))
    enclosed = []
    while gaps:
        run = gaps.pop()
        region = [run]
        sealed = True
        for a, b, y, z in region:
            for dy, dz in _NEIGHBORS:
                yy, zz = y+dy, z+dz
                pad = 0 if dy and dz else 1
                row = rows.get((yy, zz))
                if not row:
                    sealed = False
                    continue
                if row[0] > a-pad or row[-1] < b+pad:
                    sealed = False
                for j in range(max(1, bisect_right(row, a-pad)), len(row)):
                    x0, x1 = row[j-1]+1, row[j]-1
                    if x0 > b+pad:
                        break
                    other = (x0, x1, yy, zz)
                    if other in gaps:
                        gaps.remove(other)
                        region.append(other)
        if sealed:
            enclosed.extend(region)
    for a, b, y, z in enclosed:
        for x in range(a, b+1):
            field[x, y, z] = field[a-1, y, z]


_NEIGHBORS = tuple(p for p in product((-1, 0, 1), repeat=2) if p != (0, 0))


# Cube corners use a three-bit address. Each face is CCW viewed
# from outside the cell. Checkerboards always isolate filled corners,
# so both neighbours select exactly the same boundary segments.
_CORNERS = tuple(product(range(2), repeat=3))
_FACES = ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1),
          (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3))


def _tile(mask):
    links = {}
    for face in _FACES:
        for i, p in enumerate(face):
            q = face[i-1]
            if mask >> p & 1 and not mask >> q & 1:
                j = i
                while mask >> face[(j+1) % 4] & 1:
                    j = (j+1) % 4
                # Reverse the boundary of the filled face to seal it.
                links[p, q] = (face[j], face[(j+1) % 4])
    vertices, triangles = [], []
    while links:
        start = edge = next(iter(links))
        loop = []
        while True:
            p, q = edge
            loop.append(len(vertices))
            vertices.append((tuple(x+y for x, y in zip(_CORNERS[p], _CORNERS[q])), p))
            edge = links.pop(edge)
            if edge == start:
                break
        if len(loop) == 3:
            triangles.append(tuple(loop))
        elif len(loop) == 4:
            a, b, c, d = loop
            triangles.extend(((a, b, c), (c, d, a)))
        else:
            center = len(vertices)
            vertices.append(((1, 1, 1), start[0]))
            triangles.extend((center, loop[i-1], p) for i, p in enumerate(loop))
    return vertices, triangles


_TILES = tuple(_tile(i) for i in range(256))
_XYZ = Struct("<fff")


def build(plan):
    """Make one indexed Surface using all parts, independent of their names."""
    origin, step, field = _raster(list(_segments(plan)))
    cells = {}
    for p in field:
        for bit, corner in enumerate(_CORNERS):
            cell = _sub(p, corner)
            cells[cell] = cells.get(cell, 0) | 1 << bit
    positions, sums, colors, indices = [], [], [], []
    lookup = {}
    for (x, y, z), mask in cells.items():
        if mask == 255:
            continue
        vertices, triangles = _TILES[mask]
        local = []
        for (i, j, k), source in vertices:
            key = 2*x+i, 2*y+j, 2*z+k
            if key not in lookup:
                lookup[key] = len(positions)
                point = [a + step*.5*b for a, b in zip(origin, key)]
                positions.append(list(_XYZ.unpack(_XYZ.pack(*point))))
                sums.append([0., 0., 0.])
                a, b, c = _CORNERS[source]
                colors.append(list(field[x+a, y+b, z+c][1]))
            local.append(lookup[key])
        for i, j, k in triangles:
            a, b, c = local[i], local[j], local[k]
            indices.extend((a, b, c))
            area = _cross(_sub(positions[b], positions[a]), _sub(positions[c], positions[a]))
            if not any(area):
                raise ValueError("degenerate surface")
            for idx in (a, b, c):
                acc = sums[idx]
                acc[0] += area[0]
                acc[1] += area[1]
                acc[2] += area[2]
    if not indices:
        raise ValueError("empty surface")
    return dict(positions=positions, normals=[list(_unit(v)) for v in sums],
                colors=colors, indices=indices)
