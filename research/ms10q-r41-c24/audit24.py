"""GPU-TWIN: exempt — independent offline surface diagnostics."""
from collections import Counter, defaultdict
from seam24 import check


def geometry(s):
    return tuple(map(tuple,s["positions"])), tuple(s["indices"])


def inspect(surface, *, parents=None, source=None):
    points, indices = geometry(surface)
    if source is not None and geometry(source) != (points,indices):
        raise ValueError("assignment changed geometry")
    if len(indices)%3 or any(type(i)!=int or not 0<=i<len(points) for i in indices):
        raise ValueError("bad indices")
    seen, uses, owners = set(), Counter(), defaultdict(set)
    if parents is not None and len(surface["face_parts"])!=len(indices)//3:
        raise ValueError("face count")
    for f in range(len(indices)//3):
        tri = tuple(points[i] for i in indices[3*f:3*f+3])
        key = tuple(sorted(tri))
        if key in seen:
            raise ValueError("double face")
        seen.add(key)
        for i,v in enumerate(tri):
            uses[tuple(sorted((v,tri[i-1])))] += 1
            if parents is not None:
                owners[v].add(surface["face_parts"][f])
    if any(n>2 for n in uses.values()):
        raise ValueError("multiple sheets")
    if any(len(parts)>2 for parts in owners.values()):
        raise ValueError("boundary branch")
    del seen, uses, owners
    return check(surface,parents=parents)
