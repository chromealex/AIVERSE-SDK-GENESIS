"""Adaptive dual surface nets on C1 dyadic leaves. Offline, binary64."""
from math import fsum, isfinite
from struct import Struct


_F32 = Struct("<fff")
# GPU-TWIN: exempt — offline asset extraction only.
_PROBES = ((0,0,0), (-1,0,0), (1,0,0), (0,-1,0), (0,1,0), (0,0,-1), (0,0,1))


_EDGES = tuple((axis, a, a | (1 << axis))
               for axis in range(3) for a in range(8) if not a & (1 << axis))


def _parent(cell):
    x, y, z, h = cell
    s = h * 2
    return x & -s, y & -s, z & -s, s


def _index(leaves, depth, limit):
    side = 1 << depth
    cells, branches = set(), set()
    for item in leaves:
        if (not isinstance(item, (list, tuple)) or len(item) != 4 or
                any(type(n) is not int for n in item)):
            raise ValueError("invalid leaf")
        cell = tuple(item)
        h = cell[3]
        if (h <= 0 or h > side or h & (h - 1) or
                any(n < 0 or n >= side or n % h for n in cell[:3])):
            raise ValueError("misaligned leaf")
        if cell in cells or cell in branches:
            raise ValueError("overlapping leaves")
        cells.add(cell)
        if len(cells) > limit:
            raise ValueError("leaf budget exceeded")
        while cell[3] < side:
            cell = _parent(cell)
            if cell in branches:
                break
            if cell in cells:
                raise ValueError("overlapping leaves")
            branches.add(cell)
    return cells, branches


def _simple(mask):
    # Each sign must be a single edge-connected corner component.
    seen = mask & -mask
    while True:
        prev = seen
        for bit, low in ((1, 0x55), (2, 0x33), (4, 0x0f)):
            seen |= mask & (((seen & low) << bit) | ((seen >> bit) & low))
        if seen == prev:
            return seen == mask


def _uniform(cell, inside, value):
    """Refuse an observed hidden sign. Only the tree may refine cells."""
    x, y, z, h = cell
    if h == 1:
        return
    r = h // 2
    for a, b, c in _PROBES:
        s = value(x+(1+a)*r, y+(1+b)*r, z+(1+c)*r)
        if type(s) not in (int, float) or not isfinite(s):
            raise ValueError("nonfinite intermediate sample")
        if (s < 0) != inside:
            raise ValueError("unresolved interior sign in uniform leaf")


def _mixed(cells, origin, step, value):
    positions, vertices, cuts = [], {}, []
    for cell in sorted(cells):
        x, y, z, h = cell
        points = [(x + h*(a & 1), y + h*((a >> 1) & 1), z + h*(a >> 2))
                  for a in range(8)]
        d = [value(*p) for p in points]
        if any(type(s) not in (int, float) or not isfinite(s) for s in d):
            raise ValueError("nonfinite lattice sample")
        signs = sum(1 << i for i, s in enumerate(d) if s < 0)
        if signs in (0, 255):
            _uniform(cell, signs == 255, value)
            continue
        if not (_simple(signs) and _simple(255 ^ signs)):
            raise ValueError("ambiguous mixed leaf")
        crossings = []
        for axis, a, b in _EDGES:
            inside = d[a] < 0
            if inside == (d[b] < 0):
                continue
            p = points[a]
            cuts.append((p, axis, h, inside, cell))
            q = list(p)
            # Scale before division to handle opposite large finite distances.
            scale = max(abs(d[a]), abs(d[b]))
            u, v = abs(d[a])/scale, abs(d[b])/scale
            q[axis] += h*(u/(u+v))
            crossings.append(q)
        xyz = tuple(o + step*(fsum(col)/len(crossings))
                    for o, col in zip(origin, zip(*crossings)))
        if not all(map(isfinite, xyz)):
            raise ValueError("nonfinite dual vertex")
        vertices[cell] = len(positions)
        positions.append(xyz)
    if not positions or len(set(positions)) != len(positions):
        raise ValueError("empty or coincident dual vertices")
    return positions, vertices, cuts


def _ring(p, axis, h, owner, cells, branches, vertices, side):
    # The four octants sharing the edge, in positive right-hand order.
    # A branch in any octant subdivides this edge. Its children emit instead.
    a, b = (axis+1) % 3, (axis+2) % 3
    incident = []
    for i, j in ((-1,-1), (0,-1), (0,0), (-1,0)):
        q = list(p)
        q[a] += h*i
        q[b] += h*j
        cell = (*q, h)
        if cell in branches:
            return ()
        if min(q) < 0 or max(q) >= side:
            raise ValueError("open lattice boundary")
        while cell not in cells and cell[3] < side:
            cell = _parent(cell)
        incident.append(cell)
    # A coarse leaf spanning two quadrants cannot emit this finer segment.
    if min(c for c in incident if c[3] == h) != owner:
        return ()
    ring = []
    for cell in incident:
        if cell not in vertices:
            raise ValueError("missing mixed incident leaf")
        idx = vertices[cell]
        if not ring or idx != ring[-1]:
            ring.append(idx)
    if ring[0] == ring[-1]:
        ring.pop()
    if len(ring) < 3 or len(set(ring)) != len(ring):
        raise ValueError("ambiguous dual ring")
    return ring


def _split(ring, pos):
    if len(ring) == 3:
        return (tuple(ring),)
    a, b, c, d = ring

    def length2(u, v):
        return sum((x-y)**2 for x, y in zip(pos[u], pos[v]))

    if length2(a, c) <= length2(b, d):
        return (a, b, c), (a, c, d)
    return (a, b, d), (b, c, d)


def _closed(fans):
    # Each link is a single directed cycle. This also pairs every half-edge.
    for nxt in fans:
        if len(nxt) < 3:
            raise ValueError("open or unused dual vertex")
        start = k = next(iter(nxt))
        while k in nxt:
            k = nxt.pop(k)
        if k != start or nxt:
            raise ValueError("open or split dual fan")


def _packed(pos):
    try:
        packed = [_F32.unpack(_F32.pack(*p)) for p in pos]
    except OverflowError as exc:
        raise ValueError("dual vertex outside float32") from exc
    if len(set(packed)) != len(pos):
        raise ValueError("coincident float32 vertices")
    return packed


def _components(fans, packed):
    """Traverse each shell. A positive total could hide an inward component."""
    seen = bytearray(len(fans))
    for root in range(len(fans)):
        if seen[root]:
            continue
        origin = packed[root]
        stack = [root]
        seen[root] = 1

        def volumes():
            while stack:
                a = stack.pop()
                x, y, z = (p-o for p, o in zip(packed[a], origin))
                for b, c in fans[a].items():
                    if not seen[b]:
                        stack.append(b)
                        seen[b] = 1
                    if a < b and a < c:
                        u, v, w = (p-o for p, o in zip(packed[b], origin))
                        i, j, k = (p-o for p, o in zip(packed[c], origin))
                        yield x*(v*k-w*j) + y*(w*i-u*k) + z*(u*j-v*i)

        if fsum(volumes()) <= 0:
            raise ValueError("inward or flat dual component")


def extract(leaves, config, value):
    """Emit shared world positions and flat outward indices, or refuse."""
    try:
        origin = tuple(config["origin"])
        step, depth = config["step"], config["depth"]
        limit, budget = config["max_leaves"], config["max_triangles"]
        if (len(origin) != 3 or not all(map(isfinite, origin)) or
                not isfinite(step) or step <= 0 or type(depth) is not int or
                not 0 <= depth <= 18 or type(limit) is not int or limit <= 0 or
                type(budget) is not int or budget <= 0):
            raise ValueError("invalid extraction limits")
        cells, branches = _index(leaves, depth, limit)
        pos, vertices, cuts = _mixed(cells, origin, step, value)
    except (TypeError, KeyError, OverflowError) as exc:
        raise ValueError("invalid extraction input") from exc
    packed = _packed(pos)
    faces = []
    fans = [{} for _ in pos]
    for p, axis, h, outward, owner in cuts:
        ring = _ring(p, axis, h, owner, cells, branches, vertices, 1 << depth)
        if not ring:
            continue
        for a, b, c in _split(ring, pos):
            u, v = (axis+1) % 3, (axis+2) % 3
            x, y, z = pos[a], pos[b], pos[c]
            area = (y[u]-x[u])*(z[v]-x[v]) - (y[v]-x[v])*(z[u]-x[u])
            if not isfinite(area) or area <= 0:
                raise ValueError("collapsed or folded dual triangle")
            x, y, z = packed[a], packed[b], packed[c]
            if (y[u]-x[u])*(z[v]-x[v]) <= (y[v]-x[v])*(z[u]-x[u]):
                raise ValueError("collapsed or folded float32 triangle")
            if not outward:
                b, c = c, b
            if len(faces) >= 3*budget:
                raise ValueError("triangle budget exceeded")
            for i, j, k in ((a,b,c), (b,c,a), (c,a,b)):
                if j in fans[i]:
                    raise ValueError("repeated directed edge")
                fans[i][j] = k
            faces.extend((a, b, c))
    _components(fans, packed)
    _closed(fans)
    return dict(positions=pos, indices=faces)
