"""R1 offline join proposal. No runtime state. Mandatory decoded gates remain.
GPU-TWIN: exempt — optional offline authoring on a frozen indexed surface.
"""
from math import atan2, cos, degrees, dist, hypot, pi
from struct import Struct
from .mesh import _cross, _dot, _sub, _unit, angle_normals

_PACK = Struct("<3f")
_COS = cos(pi/6)


def require_angles(stats):
    if stats["above_after"] or not stats["max_after"] <= 30:
        raise ValueError("unresolved face_angle")


def _protected(plan, surface, faces, radius, region):
    """Lock potential hits for original section and endpoint probes.

    An immobile triangle preserves the crossing. A movable triangle has
    at least one separating coordinate even after the whole allowed step.
    Lock seam segments near interface cutting planes for the same reason.
    """
    from . import sections
    from collections import defaultdict
    locked = set()
    parts = {p["id"]:p for p in plan["parts"]}
    xyz = surface["positions"]
    by_owner = defaultdict(list)
    for tri,owner in zip(faces,surface["faceParts"],strict=True):
        if any(v in region for v in tri):
            by_owner[owner].append(tri)
    loops = defaultdict(list)
    for link in surface["joins"]:
        child,parent,loop = link["child"],link["parent"],link["loop"]
        loops[child,0].append(loop)
        start = parts[child]["points"][0]
        axis = parts[parent]["points"]
        if start == axis[0] or start == axis[-1]:
            loops[parent,0 if start == axis[0] else 2*(len(axis)-1)].append(loop)
    for name,tris in by_owner.items():
        part = parts[name]
        basis = sections.frames(part)
        last = 2*(len(part["points"])-1)
        vertices = sorted({v for tri in tris for v in tri})
        for k in range(last+1):
            i = min(k//2,last//2-1)
            p,r,frame = sections.sample(part,i,k*.5-i,basis)
            eps = 2**-20*max(map(abs, (*p,*r)))
            def half(v,n):
                d = _dot(_sub(xyz[v],p),n)
                margin = .06*radius[v]+eps
                return 1 if d>margin else -1 if d < -margin else 0
            if (name,k) in loops:
                for loop in loops[name,k]:
                    for a,b in zip(loop,loop[1:]+loop[:1]):
                        if any(half(a,n)*half(b,n) <= 0 for n in frame[:2]):
                            locked.update((a,b))
                continue
            sides = {v:tuple(half(v,n) for n in frame) for v in vertices}
            for a,b,c in tris:
                u,v,t = (abs(x+y+z)<3 for x,y,z in zip(sides[a],sides[b],sides[c]))
                if (t and (u or v)) or (k in (0,last) and u and v):
                    locked.update((a,b,c))
    return locked


def propose(plan, surface):
    if surface["sharpEdges"]:
        raise ValueError("unregistered sharp edge")
    base = surface["positions"]
    pos = list(base)
    it = iter(surface["indices"])
    faces = list(zip(it, it, it, strict=True))
    incidence = [[] for _ in base]
    adjacent = [[] for _ in faces]
    radii = {p["id"]: min(min(r) for r in p["radii"]) for p in plan["parts"]}
    radius = [float("inf")]*len(base)
    owners = surface["faceParts"]
    seam, pending = set(), {}
    for i, (face, owner) in enumerate(zip(faces, owners, strict=True)):
        for k, x in enumerate(face):
            y = face[k-1]
            incidence[x].append(i)
            radius[x] = min(radius[x], radii[owner])
            j = pending.pop((y,x), None)
            if j is None:
                if (x,y) in pending:
                    raise ValueError("winding")
                pending[x,y] = i
            else:
                adjacent[i].append(j)
                adjacent[j].append(i)
                if owner != owners[j]:
                    seam.update((x,y))
    if pending or not faces or not all(incidence):
        raise ValueError("unfinished surface")
    region = seam
    for _ in range(2):
        region = {v for x in region for f in incidence[x] for v in faces[f]}

    locked = _protected(plan,surface,faces,radius,region)
    region = region - locked

    def normal(f):
        a,b,c = (pos[v] for v in faces[f])
        return _unit(_cross(_sub(b,a), _sub(c,a)))

    initial = [normal(i) for i in range(len(faces))]
    units = initial.copy()

    def summary():
        angles = [degrees(atan2(hypot(*_cross(units[i],units[j])), _dot(units[i],units[j])))
                  for i, row in enumerate(adjacent) for j in row if i < j]
        return max(angles), sum(a > 30 for a in angles)

    before, above = summary()

    def improve(x):
        # Gradient of squared positive dihedral cosine deficits. Moving
        # a corner along its face normal rotates that face about the
        # opposite edge. Tangential motion has zero first derivative.
        fan = incidence[x]
        links = [(i,j) for i in fan for j in adjacent[i] if j not in fan or i < j]
        old = pos[x]
        grad = [0.,0.,0.]
        for i in fan:
            tri = faces[i]
            k = tri.index(x)
            a,b = pos[tri[k-1]], pos[tri[k-2]]
            e = _unit(_sub(b,a))
            d = _sub(old,a)
            h = _sub(d, tuple(t*_dot(d,e) for t in e))
            scale = _dot(h,h)
            n = units[i]
            weight = 0.
            for j in adjacent[i]:
                other = units[j]
                weight -= max(0.,_COS-_dot(n,other))*_dot(h,other)/scale
            for k in range(3):
                grad[k] += weight*n[k]
        if not hypot(*grad):
            return False
        direction = _unit(grad)

        def score():
            costs = [max(0.,_COS-_dot(units[i],units[j])) for i,j in links]
            return max(costs), sum(c > 0 for c in costs), sum(c*c for c in costs)

        current = score()
        # A non-acute incident pair can rotate an averaged vertex normal
        # behind a face. Check actual corner-weighted fans in this case.
        touched = sorted({v for i in fan for v in faces[i]})

        def facing(v):
            ns = incidence[v]
            if all(_dot(units[i],units[j]) > 0 for i in ns for j in ns):
                return True
            total = [0.,0.,0.]
            for i in ns:
                tri = faces[i]
                k = tri.index(v)
                a,b = (_sub(pos[tri[t]],pos[v]) for t in (k-1,k-2))
                w = atan2(hypot(*_cross(a,b)),_dot(a,b))
                for k in range(3):
                    total[k] += w*units[i][k]
            return all(_dot(units[i],total) > 0 for i in ns)

        limit = .06*radius[x]
        for step in (1.,.5,.25,.125,.0625,.03125):
            delta = [a-b+step*limit*t for a,b,t in zip(old,base[x],direction)]
            factor = min(1.,.99999*limit/(hypot(*delta) or limit))
            q = list(_PACK.unpack(_PACK.pack(*(a+factor*t for a,t in zip(base[x],delta)))))
            if dist(q,base[x]) > limit or q == old:
                continue
            pos[x] = q
            try:
                candidate = [normal(i) for i in fan]
            except ValueError:
                continue
            if any(_dot(n,initial[i]) <= 0 for n,i in zip(candidate,fan)):
                continue
            for i,n in zip(fan,candidate):
                units[i] = n
            new = score()
            if (new[0] <= current[0] and new[1] <= current[1] and new[2] < current[2]
                    and all(facing(v) for v in touched)):
                return True
        pos[x] = old
        for i in fan:
            units[i] = normal(i)
        return False

    for _ in range(6):
        active = sorted({x for i,row in enumerate(adjacent) for j in row if i<j
                         and _dot(units[i],units[j]) < _COS
                         for x in faces[i]+faces[j] if x in region})
        if not sum(improve(x) for x in active):
            break
    if len(set(map(tuple,pos))) != len(pos):
        raise ValueError("coincident vertices")
    after, remaining = summary()
    normals = angle_normals(pos,surface["indices"])
    if any(_dot(units[i],normals[x]) <= 0 for i,tri in enumerate(faces) for x in tri):
        raise ValueError("back-facing corner")
    stats = dict(locked=len(locked),max_before=before, max_after=after, above_before=above,
                 above_after=remaining, moved=sum(a!=b for a,b in zip(pos,base)),
                 max_fraction=max(dist(a,b)/r for a,b,r in zip(pos,base,radius)))
    return dict(surface,positions=pos,normals=normals), stats
