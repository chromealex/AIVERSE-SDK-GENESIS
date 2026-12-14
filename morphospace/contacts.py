"""Exact transverse witnesses on unmodified C23 tools, before the C7 cut.
GPU-TWIN: exempt — offline asset preparation only, no simulation state.
"""
from collections import defaultdict, deque
from fractions import Fraction
from itertools import combinations
from math import isfinite
from typing import NamedTuple


class Triple(NamedTuple):
    parts: tuple
    faces: tuple
    xyz: tuple


class ContactGraph:
    def __init__(self, names, edges, triples):
        self._adj = {name: {} for name in names}
        for (a, b), pair in edges.items():
            self._adj[a][b] = pair
            self._adj[b][a] = pair[::-1]
        self.triples = tuple(sorted(triples))

    def _check(self, a, b):
        if a == b or a not in self._adj or b not in self._adj:
            raise ValueError("invalid contact endpoints")

    def path(self, a, b):
        self._check(a, b)
        queue = deque([(a,)])
        seen = {a}
        while queue:
            path = queue.popleft()
            for other in sorted(self._adj[path[-1]]):
                if other == b:
                    return path + (b,)
                if other not in seen:
                    seen.add(other)
                    queue.append(path + (other,))
        return ()

    def kind(self, a, b):
        path = self.path(a, b)
        return "direct" if len(path) == 2 else "indirect" if path else "separate"

    def require_direct(self, a, b):
        self._check(a, b)
        if b not in self._adj[a]:
            raise ValueError(f"{self.kind(a,b)} contact {a}/{b}")
        return self._adj[a][b]

    def require_group(self, host, children):
        children = tuple(children)
        if not children or len(children) != len(set(children)):
            raise ValueError("empty or duplicate contact group")
        return tuple(self.require_direct(host, child) for child in children)


def _sub(a, b):
    return a[0]-b[0], a[1]-b[1], a[2]-b[2]


def _cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def _dot(a, b):
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]


def _interval(tri, plane, k):
    n, h = plane
    d = [_dot(n, p)-h for p in tri]
    if not min(d) < 0 < max(d):
        return None
    # Intersect the open triangle with the other plane along a common axis.
    cuts = []
    for i, t in enumerate(d):
        s = d[i-1]
        if t == 0:
            cuts.append(tri[i][k])
        elif t*s < 0:
            cuts.append(Fraction(t*tri[i-1][k]-s*tri[i][k], t-s))
    return min(cuts), max(cuts)


def _direct(tris, planes, i, j):
    line = _cross(planes[i][0], planes[j][0])
    if not any(line):
        return False
    k = max(range(3), key=lambda x: abs(line[x]))
    a = _interval(tris[i], planes[j], k)
    b = a and _interval(tris[j], planes[i], k)
    return bool(b and a[0] < b[1] and b[0] < a[1])


def _meet(keys, tris, planes, scale):
    n, h = zip(*(planes[i] for i in keys))
    cof = [_cross(n[i-2], n[i-1]) for i in range(3)]
    det = _dot(n[0], cof[0])
    if not det:
        return None
    num = tuple(sum(h[i]*cof[i][k] for i in range(3)) for k in range(3))
    for key in keys:
        tri = tris[key]
        for i, b in enumerate(tri):
            a = tri[i-1]
            v = tuple(x-det*y for x, y in zip(num, a))
            if _dot(planes[key][0], _cross(_sub(b, a), v))*det <= 0:
                return None
    return tuple(Fraction(x, det*scale) for x in num)


def _box(items):
    return tuple((min(a), max(b)) for a, b in (zip(*axis) for axis in zip(*items)))


def _tree(keys, bounds):
    box = _box([bounds[i] for i in keys])
    if len(keys) <= 8:
        return box, keys, None
    k = max(range(3), key=lambda x: box[x][1]-box[x][0])
    keys.sort(key=lambda i: sum(bounds[i][k]))
    mid = len(keys)//2
    return box, _tree(keys[:mid], bounds), _tree(keys[mid:], bounds)


def _overlap(a, b):
    return all(x <= v and u <= y for (x,y),(u,v) in zip(a,b))


def _pairs(a, b, bounds):
    if not _overlap(a[0], b[0]):
        return
    if a[2]:
        yield from _pairs(a[1], b, bounds)
        yield from _pairs(a[2], b, bounds)
    elif b[2]:
        yield from _pairs(a, b[1], bounds)
        yield from _pairs(a, b[2], bounds)
    else:
        for i in a[1]:
            for j in b[1]:
                if _overlap(bounds[i], bounds[j]):
                    yield i, j


def classify(parts, faces, pos):
    """C7 input order. Face numbers are zero-based within each part."""
    names = [p["id"] for p in parts]
    if (not names or not all(isinstance(n,str) and n for n in names)
            or len(set(names)) != len(names) or len(names) != len(faces)):
        raise ValueError("invalid contact ownership")
    if any(len(p)!=3 or any(type(x) not in (float,int) or not isfinite(x) for x in p)
           for p in pos):
        raise ValueError("invalid position")
    # Convert the binary coordinates exactly, including extreme scale ratios.
    ratios = [[x.as_integer_ratio() for x in p] for p in pos]
    scale = max((d for p in ratios for _,d in p), default=1)
    grid = [tuple(n*(scale//d) for n,d in p) for p in ratios]
    tris, planes, bounds, trees = {}, {}, {}, {}
    for name, sheet in zip(names, faces):
        keys = []
        for j, face in enumerate(sheet):
            if len(face)!=3 or any(type(i)!=int or not 0<=i<len(grid) for i in face):
                raise ValueError("invalid face")
            key = name, j
            a,b,c = tris[key] = tuple(grid[i] for i in face)
            n = _cross(_sub(b,a), _sub(c,a))
            if not any(n):
                raise ValueError("degenerate contact face")
            planes[key] = n, _dot(n,a)
            bounds[key] = tuple((min(x),max(x)) for x in zip(a,b,c))
            keys.append(key)
        if not keys:
            raise ValueError("empty contact sheet")
        trees[name] = _tree(keys, bounds)
    edges, later, triples = {}, defaultdict(set), []
    for a,b in combinations(sorted(names), 2):
        for i,j in _pairs(trees[a], trees[b], bounds):
            if _direct(tris, planes, i, j):
                later[i].add(j)
                pair = i[1],j[1]
                edges[a,b] = min(pair, edges.get((a,b), pair))
    for i,adj in later.items():
        for j in adj:
            for k in adj.intersection(later.get(j, ())):
                xyz = _meet((i,j,k), tris, planes, scale)
                if xyz is not None:
                    owners, local = zip(i,j,k)
                    triples.append(Triple(owners, local, xyz))
    return ContactGraph(names, edges, triples)


def analyze(plan, surface):
    parts = plan["parts"]
    table = {p["id"]: [] for p in parts}
    labels, idx = surface["face_parts"], surface["indices"]
    if len(idx)!=3*len(labels) or set(labels)!=table.keys():
        raise ValueError("stale contact ownership")
    for j, name in enumerate(labels):
        table[name].append(idx[3*j:3*j+3])
    return classify(parts, list(table.values()), surface["positions"])


def guard(parts, faces, pos):
    """C7 _arrange precondition for one host and its direct children."""
    host = parts[0]["id"] if parts else None
    if not host or any(p.get("parent") != host for p in parts[1:]):
        raise ValueError("invalid contact parent")
    graph = classify(parts, faces, pos)
    graph.require_group(host, [p["id"] for p in parts[1:]])
    return graph
