"""R4 face provenance. GPU-TWIN: exempt — offline asset preparation."""
from collections import defaultdict
from math import isfinite

from .. import mesh


def _need(ok, reason):
    if not ok:
        raise ValueError("R4 attribution: " + reason)


def _cycles(links):
    # Each edge is oriented on the child patch. No sorting by geometry.
    successor = {}
    for a,b in links:
        _need(a not in successor, "branching boundary")
        successor[a] = b
    _need(set(successor) == set(successor.values()), "open or ambiguous boundary")
    for start in sorted(successor):
        if start not in successor:
            continue
        loop = []
        x = start
        while x in successor:
            loop.append(x)
            x = successor.pop(x)
        _need(x == start and len(loop) >= 3, "degenerate boundary")
        yield loop


def _assign(plan, surface, sample):
    parts = {}
    parents = {}
    for p in plan["parts"]:
        name, parent = p["id"], p["parent"]
        _need(type(name) is str and name and name not in parts, "duplicate or invalid source")
        _need(parent is None or parent in parts, "unknown parent")
        color = p["color"]
        _need(len(color)==4 and color[3]==1 and all(type(x) in (float,int)
              and 0<=x<=1 for x in color), "invalid RGBA")
        parts[name] = p
        parents[name] = parent
    rank = {key:i for i,key in enumerate(parts)}
    xyz = [tuple(p) for p in surface["positions"]]
    ids = list(surface["indices"])
    _need(xyz and ids and len(ids)%3==0, "missing or incomplete triangles")
    _need(all(len(p)==3 and all(type(x) in (int,float) and isfinite(x) for x in p)
              for p in xyz), "nonfinite position")
    _need(len(set(xyz)) == len(xyz), "not an exact weld")
    n = len(xyz)
    _need(all(type(i) is int and 0<=i<n for i in ids), "invalid index")
    owners = []
    votes = [{} for _ in xyz]
    pending, borders = {}, defaultdict(list)
    for a,b,c in zip(*[iter(ids)]*3):
        x,y,z = (xyz[i] for i in sorted((a,b,c)))
        cross = mesh._cross(mesh._sub(y,x),mesh._sub(z,x))
        _need(any(cross) and all(map(isfinite,cross)), "zero or invalid area")
        center = tuple(((i+j)+k)/3 for i,j,k in zip(x,y,z))
        _need(all(map(isfinite,center)), "invalid centroid")
        distance, owner = sample(center)
        _need(type(distance) in (float,int) and isfinite(distance)
              and type(owner) is str and owner in parts, "invalid field witness")
        owners.append(owner)
        for u,v in ((a,b),(b,c),(c,a)):
            votes[u][owner] = votes[u].get(owner,0)+1
            _need((u,v) not in pending, "repeated directed edge")
            if (v,u) not in pending:
                pending[u,v] = owner
                continue
            other = pending.pop((v,u))
            if owner == other:
                continue
            roots = parents[owner] is parents[other] is None
            if parents[owner] == other or (roots and rank[owner] > rank[other]):
                borders[owner,other].append((u,v))
            elif parents[other] == owner or roots:
                borders[other,owner].append((v,u))
            else:
                raise ValueError("R4 attribution: foreign contact")
    _need(not pending, "unpaired edge")
    _need(set(owners)==set(parts), "swallowed source")
    _need(all(votes), "unused vertex")
    _need(all(parent is None or (name,parent) in borders
              for name,parent in parents.items()), "missing direct attachment")
    attachments = []
    for child,parent in sorted(borders, key=lambda pair:(rank[pair[0]],rank[pair[1]])):
        for loop in _cycles(borders[child,parent]):
            attachments.append(dict(child=child,parent=parent,boundary=loop))
    joins = [dict(child=a["child"],parent=a["parent"],loop=a["boundary"])
             for a in attachments]
    # Reuse the Q1 incidence and connected-patch check before UV duplication.
    mesh._check_boundaries(ids,owners,joins,parents,n)
    colors = []
    for vote in votes:
        winner = min(vote,key=lambda k:(-vote[k],rank[k]))
        colors.append(list(parts[winner]["color"]))
    return dict(positions=[list(p) for p in xyz], indices=ids, colors=colors,
                face_parts=owners, attachments=attachments, sharp_edges=[])


def assign(plan, surface, sample):
    """Use the C7 minimum at each triangle centre. Never repair by relabelling."""
    try:
        return _assign(plan, surface, sample)
    except (TypeError, KeyError, IndexError, ArithmeticError, AttributeError) as error:
        raise ValueError("R4 attribution: malformed input") from error
