"""R2 pre-cut contact classification on closed oriented triangle sheets.
GPU-TWIN: exempt — offline asset preparation from one immutable snapshot.
"""
from itertools import combinations
from math import isfinite
from .contacts import ContactGraph, _cross, _direct, _dot, _sub, _tree, _overlap


def _closed(faces):
    # Every edge needs one opposite and every triangle must be reachable.
    edges = {}
    for i, face in enumerate(faces):
        for j, a in enumerate(face):
            key = a,face[j-1]
            if key in edges:
                return False
            edges[key] = i
    seen, stack = set(), [0]
    while stack:
        i = stack.pop()
        if i in seen:
            continue
        seen.add(i)
        for j, a in enumerate(faces[i]):
            k = edges.get((faces[i][j-1],a))
            if k is None:
                return False
            stack.append(k)
    return len(seen)==len(faces)


def _touch(a,b,na,nb):
    # Closed separating axes including in-plane axes for coplanar faces.
    ea = [_sub(p,a[i-1]) for i,p in enumerate(a)]
    eb = [_sub(p,b[i-1]) for i,p in enumerate(b)]
    axes = [na,nb]
    axes.extend(_cross(u,v) for u in ea for v in eb)
    if not any(_cross(na,nb)):
        axes.extend(_cross(na,u) for u in ea+eb)
    for n in axes:
        x = [_dot(n,p) for p in a]
        y = [_dot(n,p) for p in b]
        if max(x)<min(y) or max(y)<min(x):
            return False
    return True


def _inside(point, sheet):
    # Called only after proving disjoint boundaries. Discard edge/vertex rays.
    for k in range(1,10):
        ray = (1,k,k*k+1)
        hits = 0
        for tri,(n,h) in zip(sheet.tris,sheet.planes):
            den = _dot(ray,n)
            t = h-_dot(point,n)
            if den==t==0:
                break
            if den*t<=0:
                continue
            signs = []
            for i,b in enumerate(tri):
                a = tri[i-1]
                v = tuple(den*(x-y)+t*z for x,y,z in zip(point,a,ray))
                signs.append(_dot(_cross(_sub(b,a),v),n)*den)
            if min(signs)<0:
                continue
            if min(signs)==0:
                break
            hits += 1
        else:
            return bool(hits%2)
    return None


class _Sheet:
    def __init__(self, faces, grid):
        if not faces:
            raise ValueError("empty contact sheet")
        self.tris, self.planes, self.bounds = [], [], []
        for face in faces:
            if len(face)!=3 or any(type(i)!=int or not 0<=i<len(grid) for i in face):
                raise ValueError("invalid contact face")
            tri = tuple(grid[i] for i in face)
            a,b,c = tri
            n = _cross(_sub(b,a),_sub(c,a))
            if not any(n):
                raise ValueError("degenerate contact face")
            self.tris.append(tri)
            self.planes.append((n,_dot(n,a)))
            self.bounds.append(tuple((min(x),max(x)) for x in zip(*tri)))
        self.closed = _closed(faces)
        self.tree = _tree(list(range(len(faces))),self.bounds)


def _relation(a,b):
    if not a.closed or not b.closed:
        return "unknown",None
    if not _overlap(a.tree[0],b.tree[0]):
        return "gap",None
    touch = False
    # The two trees use independent local indices.
    for i,j in _between(a.tree,b.tree,a.bounds,b.bounds):
        tris = a.tris[i],b.tris[j]
        planes = a.planes[i],b.planes[j]
        if _direct(tris,planes,0,1):
            return "transverse",(i,j)
        if not touch:
            touch = _touch(*tris,planes[0][0],planes[1][0])
    if touch:
        return "touch",None
    inside = _inside(a.tris[0][0],b)
    contains = _inside(b.tris[0][0],a)
    if inside is None or contains is None or (inside and contains):
        return "unknown",None
    return ("inside" if inside else "contains" if contains else "gap"),None


def _between(a,b,left,right):
    if not _overlap(a[0],b[0]):
        return
    if a[2]:
        yield from _between(a[1],b,left,right)
        yield from _between(a[2],b,left,right)
    elif b[2]:
        yield from _between(a,b[1],left,right)
        yield from _between(a,b[2],left,right)
    else:
        for i in a[1]:
            for j in b[1]:
                if _overlap(left[i],right[j]):
                    yield i,j


class Regions:
    def __init__(self, names, sheets):
        self._relations = {}
        edges = {}
        for a,b in combinations(sorted(names),2):
            kind, witness = _relation(sheets[a],sheets[b])
            self._relations[a,b] = kind
            self._relations[b,a] = {"inside":"contains","contains":"inside"}.get(kind,kind)
            if witness is not None:
                edges[a,b] = witness
        self.direct = tuple(edges)
        self._graph = ContactGraph(names,edges,())
        remaining = set(names)
        groups = []
        while remaining:
            a = min(remaining)
            group = tuple(sorted(x for x in remaining if x==a or self.path(a,x)))
            groups.append(group)
            remaining.difference_update(group)
        self.components = tuple(groups)

    def relation(self,a,b):
        if (a,b) not in self._relations:
            raise ValueError("invalid contact endpoints")
        return self._relations[a,b]

    def path(self,a,b):
        return self._graph.path(a,b)

    def require_direct(self,a,b):
        if self.relation(a,b)!="transverse":
            raise ValueError(f"{self.relation(a,b)} {a}/{b}")
        return self._graph.require_direct(a,b)


def classify(parts,faces,pos):
    names = [p["id"] for p in parts]
    if (len(names)!=len(faces) or not names or
            not all(isinstance(n,str) and n for n in names) or len(set(names))!=len(names)):
        raise ValueError("ambiguous owners")
    if any(len(p)!=3 or any(type(x) not in (int,float) or not isfinite(x) for x in p)
           for p in pos):
        raise ValueError("invalid position")
    scale = max((x.as_integer_ratio()[1] for p in pos for x in p),default=1)
    grid = [tuple(n*(scale//d) for n,d in map(lambda x:x.as_integer_ratio(),p)) for p in pos]
    return Regions(names,{n:_Sheet(f,grid) for n,f in zip(names,faces)})


def pair(left,right,pos):
    return classify([dict(id="L"),dict(id="R")],[left,right],pos).relation("L","R")


def trace_regions(parts,faces,pos,colors,trace):
    """Return all cuts on working arrays. Callers still check declared joins."""
    graph = classify(parts,faces,pos)
    if len(colors)!=len(pos):
        raise ValueError("missing colors")
    ids = [p["id"] for p in parts]
    work,rgba = [list(p) for p in pos],[list(c) for c in colors]
    cuts = {}
    for i,j in combinations(range(len(parts)),2):
        a,b = ids[i],ids[j]
        if graph.relation(a,b)=="gap":
            continue
        graph.require_direct(a,b)
        result = trace(list(map(tuple,faces[i])),list(map(tuple,faces[j])),
                       work,rgba,list(parts[0]["color"]))
        if not result[0]:
            raise ValueError("missing transverse trace")
        cuts[i,j] = result
    return graph,cuts,work,rgba
