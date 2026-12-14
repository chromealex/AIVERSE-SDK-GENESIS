"""R4 face provenance. GPU-TWIN: exempt — offline asset preparation."""
from array import array
from collections import defaultdict
from fractions import Fraction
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


def _dot(a, b):
    return sum(x*y for x,y in zip(a,b))


def _delta(a, b):
    return tuple(x-y for x,y in zip(a,b))


def _bands(parts):
    # Project onto the first axis without normalizing or rounding it.
    cylinders = []
    result = defaultdict(list)
    for name,p in parts.items():
        radii = p.get("radii", ())
        if len(radii) != 2 or len(set((*radii[0],*radii[1]))) != 1:
            continue
        r = Fraction(radii[0][0])
        x,y = (tuple(map(Fraction,v)) for v in p["points"])
        for other,a,b,r0 in cylinders:
            if r != r0:
                continue
            u = _delta(b,a)
            n = _dot(u,u)
            _need(n > 0, "invalid axis")
            v,w = _delta(x,a),_delta(y,a)
            l,h = sorted((_dot(v,u),_dot(w,u)))
            if any(_dot(t,u)**2 != n*_dot(t,t) for t in (v,w)):
                continue
            if max(l,0) >= min(h,n):
                continue
            _need(0 < l < n < h or l < 0 < h < n, "contained coaxial support")
            band = ((other,name),a,u,n,l,h,r*r)
            result[other].append(band)
            result[name].append(band)
        cylinders.append((name,x,y,r))
    return result


def _shared(band, point):
    pair,a,u,n,l,h,r2 = band
    v = _delta(point,a)
    t = _dot(v,u)
    if not max(l,0) <= t <= min(h,n):
        return None
    d1,d2 = min(t,n-t),min(t-l,h-t)
    # Both flat caps must be inactive: radial distance + depth >= radius.
    q = _dot(v,v)-t*t/n
    residual = r2+q-min(d1,d2)**2/n
    if residual > 0 and residual**2 > 4*r2*q:
        return None
    return pair[0] if d1 >= d2 else pair[1]


def _resolve(sample, center, parts, bands):
    distance, owner = sample(center)
    _need(type(distance) in (float,int) and isfinite(distance)
          and type(owner) is str and owner in parts, "invalid field witness")
    if len(parts) == 1:
        return owner,None
    d,key,_,margin = sample.witness(center)
    _need((d,key)==(distance,owner) and isfinite(margin) and margin>=0,
          "inconsistent witness")
    matches = []
    if owner in bands:
        point = tuple(map(Fraction,center))
        for band in bands[owner]:
            winner = _shared(band,point)
            if winner is not None:
                matches.append((winner,band[0]))
    if not matches:
        _need(margin > 0, "unresolved field tie")
        return owner,None
    _need(len(matches)==1, "multiple shared patches")
    winner,pair = matches[0]
    if len(parts)>2:
        # Keep third-party minima out of a two-way partition.
        rows = [(sample._value(row,center)[0],row[3]) for row in sample._rows]
        limit = max(value for value,key in rows if key in pair)
        _need(all(value>limit for value,key in rows if key not in pair),
              "third contributor")
    return winner,pair


def _check_links(ids, links, n):
    # Each corner maps across its outgoing edge to another corner at
    # the same vertex. Multiple cycles at one vertex are a pinched fan.
    visited = bytearray(n)
    for start,v in enumerate(ids):
        if links[start] < 0:
            continue
        _need(not visited[v], "disconnected vertex fan")
        visited[v] = 1
        i = start
        while links[i] >= 0:
            j = links[i]
            links[i] = -1
            i = j
        _need(i==start, "broken vertex fan")


def _check_patches(groups, owners, links, borders):
    strict = {o for o,g in zip(owners,groups) if g is None}
    _need(strict==set(owners), "no exclusive witness")
    patches = defaultdict(set)
    for i,g in enumerate(groups):
        if g is not None:
            patches[g].add(i)
    for pair,faces in patches.items():
        a,b = pair
        _need({owners[f] for f in faces}==set(pair), "one-sided patch")
        todo = [faces.pop()]
        seam = 0
        while todo:
            f = todo.pop()
            for k in range(3*f,3*f+3):
                j = links[k]//3
                if groups[j]==pair:
                    if owners[f]!=owners[j]:
                        seam += 1
                    if j in faces:
                        faces.remove(j)
                        todo.append(j)
        _need(not faces, "disconnected shared patch")
        edges = borders.get((b,a),())
        _need(seam and seam==2*len(edges) and len(list(_cycles(edges)))==1,
              "unproven patch boundary")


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
    bands = _bands(parts)
    groups = []
    links = array("i",[-1])*len(ids)
    for i in range(0,len(ids),3):
        a,b,c = ids[i:i+3]
        x,y,z = (xyz[i] for i in sorted((a,b,c)))
        cross = mesh._cross(mesh._sub(y,x),mesh._sub(z,x))
        _need(any(cross) and all(map(isfinite,cross)), "zero or invalid area")
        center = tuple(((i+j)+k)/3 for i,j,k in zip(x,y,z))
        _need(all(map(isfinite,center)), "invalid centroid")
        owner,group = _resolve(sample,center,parts,bands)
        groups.append(group)
        owners.append(owner)
        for k,(u,v) in enumerate(((a,b),(b,c),(c,a)),i):
            votes[u][owner] = votes[u].get(owner,0)+1
            _need((u,v) not in pending, "repeated directed edge")
            if (v,u) not in pending:
                pending[u,v] = k
                continue
            j = pending.pop((v,u))
            links[k] = j+1 if j%3!=2 else j-2
            links[j] = k+1 if k%3!=2 else k-2
            other = owners[j//3]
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
    _need(all(len(v)<=2 for v in votes), "branching owner vertex")
    _need(all(parent is None or (name,parent) in borders
              for name,parent in parents.items()), "missing direct attachment")
    _check_patches(groups,owners,links,borders)
    _check_links(ids,links,n)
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
    """Use C7 witnesses and exact shared cylindrical bands. Never repair by relabelling."""
    try:
        return _assign(plan, surface, sample)
    except (TypeError, KeyError, IndexError, ArithmeticError, AttributeError) as error:
        raise ValueError("R4 attribution: malformed input") from error
