"""Exact indexed source partition before UV splits. No geometry changes."""
from typing import NamedTuple


class HalfEdge(NamedTuple):
    a: int
    b: int
    face: int
    other: str | None
    opposite: int | None


class Component(NamedTuple):
    faces: tuple[int, ...]
    boundary: tuple[HalfEdge, ...]


def partition(regions):
    """Keep local face indices. Opposite indices are local to the other owner."""
    if not regions or any(type(k) is not str or not k for k in regions):
        raise ValueError("invalid sources")
    parents = {}
    pending = {}
    edges = {}
    used = set()

    def find(p, i):
        while p[i] != i:
            p[i] = p[p[i]]
            i = p[i]
        return i

    for key in sorted(regions):
        faces = regions[key]
        if not faces:
            raise ValueError("empty source")
        p = parents[key] = list(range(len(faces)))
        edges[key] = []
        for i, face in enumerate(faces):
            if (len(face) != 3 or any(type(x) is not int or x < 0 for x in face)
                    or len(set(face)) != 3):
                raise ValueError("invalid triangle")
            tri = tuple(sorted(face))
            if tri in used:
                raise ValueError("duplicate triangle")
            used.add(tri)
            x, y, z = face
            for a, b in ((x,y), (y,z), (z,x)):
                pair = (min(a,b), max(a,b))
                if pair not in pending:
                    pending[pair] = (key, i, a)
                    continue
                prev = pending[pair]
                if prev is None:
                    raise ValueError("nonmanifold edge")
                other, j, start = prev
                if start != b:
                    raise ValueError("edge winding")
                pending[pair] = None
                if key == other:
                    p[find(p,i)] = find(p,j)
                else:
                    edges[key].append(HalfEdge(a,b,i,other,j))
                    edges[other].append(HalfEdge(b,a,j,key,i))
    for (x,y), prev in pending.items():
        if prev is not None:
            key, i, a = prev
            edges[key].append(HalfEdge(a,y if a == x else x,i,None,None))

    result = {}
    for key, p in parents.items():
        groups = {}
        for i in range(len(p)):
            groups.setdefault(find(p,i), ([],[]))[0].append(i)
        for edge in edges[key]:
            groups[find(p,edge.face)][1].append(edge)
        result[key] = tuple(Component(tuple(fs),tuple(sorted(rim))) for fs,rim in groups.values())
    return result


def require_single(components):
    if not components or any(len(cs) != 1 for cs in components.values()):
        raise ValueError("split source patch")

def face_components(triangles):
    """C7 single-sheet API. A vertex alone is never an adjacency."""
    return [list(c.faces) for c in partition({"source": triangles})["source"]]
