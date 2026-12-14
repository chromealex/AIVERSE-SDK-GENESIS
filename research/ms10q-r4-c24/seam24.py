"""GPU-TWIN: exempt — offline diagnostic on immutable extraction output."""
from collections import defaultdict
from math import isfinite
import morphospace_geometry as q

need = q.require


def connected(nodes, adjacent):
    left = set(nodes)
    stack = [left.pop()]
    while stack:
        i = stack.pop()
        for j in adjacent[i]:
            if j in left:
                left.remove(j)
                stack.append(j)
    return not left


def borders(surface, parents, weld, edges, count):
    owners = surface["face_parts"]
    need(len(owners) == count and set(owners) == set(parents), "owner coverage")
    groups, sides = defaultdict(list), defaultdict(set)
    adj = defaultdict(list)
    for i, owner in enumerate(owners):
        groups[owner].append(i)
    for (a,b), i in edges.items():
        j = edges[b,a]
        u,v = owners[i],owners[j]
        if u == v:
            adj[i].append(j)
        else:
            sides[u,v].add((a,b))
    need(all(connected(g, adj) for g in groups.values()), "split patch")
    claimed, used = {}, set()
    for join in surface["attachments"]:
        c,p = join["child"],join["parent"]
        need(c != p and c in parents and p in parents and c not in claimed, "identity")
        need(parents[c] == p or parents[c] is parents[p] is None, "false parent")
        loop = join["boundary"]
        need(len(loop) >= 3 and all(type(i) is int and 0 <= i < len(weld)
                                    for i in loop), "boundary index")
        path = [weld[i] for i in loop]
        need(len(set(path)) == len(path) and used.isdisjoint(path), "branch")
        used.update(path)
        ring = set(zip(path, path[1:]+path[:1]))
        need(sides.pop((c,p), None) == ring and
             sides.pop((p,c), None) == {(b,a) for a,b in ring}, "seam mismatch")
        claimed[c] = p
    need(not sides, "extra seam")
    for child,parent in parents.items():
        need(parent is None or claimed.get(child) == parent, "missing parent")
        seen = set()
        while child in claimed:
            need(child not in seen, "parent cycle")
            seen.add(child)
            child = claimed[child]
    return len(used)


def _check(surface, parents, levels):
    points, indices = surface["positions"], surface["indices"]
    need(points and indices and len(indices)%3 == 0, "empty or partial")
    ids, weld = {}, []
    for p in points:
        need(len(p)==3 and all(type(x) in (float,int) and isfinite(x) for x in p), "XYZ")
        weld.append(ids.setdefault(tuple(p),len(ids)))
    need(all(type(i) is int and 0 <= i < len(weld) for i in indices) and
         len(set(indices)) == len(weld), "index coverage")
    depth = {}
    if levels is not None:
        need(len(levels)==len(weld), "levels")
        for i,k in zip(weld,levels):
            need(type(k) is int and k>=0 and depth.setdefault(i,k)==k, "level mismatch")
    # Common integer grid without intermediate floating point scaling.
    scale = max(x.as_integer_ratio()[1] for p in ids for x in p)
    grid = [tuple(n*(scale//d) for n,d in map(lambda x:x.as_integer_ratio(),p)) for p in ids]
    faces, tris, normals, boxes = [], [], [], []
    edges, links, adj = {}, defaultdict(dict), defaultdict(list)
    volume = 0
    it = iter(weld[i] for i in indices)
    for i,face in enumerate(zip(it,it,it,strict=True)):
        a,b,c = tri = tuple(grid[k] for k in face)
        normal = q.cross(q.sub(b,a),q.sub(c,a))
        need(any(normal), "degenerate")
        volume += q.dot(a,normal)
        faces.append(face)
        tris.append(tri)
        normals.append(normal)
        boxes.append(tuple((min(t),max(t)) for t in zip(*tri)))
        for j,v in enumerate(face):
            u,w = face[j-1],face[j-2]
            need((u,v) not in edges, "repeated directed edge")
            edges[u,v] = i
            links[v][u] = w
    for (u,v),i in edges.items():
        need((v,u) in edges, "open edge")
        adj[i].append(edges[v,u])
    for link in links.values():
        start = cur = next(iter(link))
        while cur in link:
            cur = link.pop(cur)
        need(cur == start and not link, "pinched fan")
    for i,j in q.overlapping(boxes):
        common = [grid[x] for x in faces[i] if x in faces[j]]
        need(not q.forbidden(tris[i],tris[j],normals[i],normals[j],common), "intersection")
    need(connected(range(len(faces)),adj), "disconnected shell")
    need(volume>0, "inward shell")
    seams = 0 if parents is None else borders(surface,parents,weld,edges,len(faces))
    mixed = sum(u<v and depth[u]!=depth[v] for u,v in edges) if depth else 0
    return dict(vertices=len(ids), faces=len(faces), edges=len(edges)//2,
                mixed=mixed, seamEdges=seams, euler=len(ids)-len(edges)//2+len(faces))


def check(surface, *, parents=None, levels=None):
    try:
        return _check(surface, parents, levels)
    except (TypeError, KeyError, IndexError, ArithmeticError, AttributeError) as exc:
        raise ValueError("malformed surface") from exc
