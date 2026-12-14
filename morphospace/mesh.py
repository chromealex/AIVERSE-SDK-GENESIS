"""Q1 shared surface authoring from an immutable Morphospace plan.

GPU-TWIN: exempt — offline asset generation, no engine runtime state.
"""
from math import atan2, cos, fsum, hypot, isfinite, pi, sin
from struct import Struct


def _sub(a, b):
    return a[0]-b[0], a[1]-b[1], a[2]-b[2]


def _cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def _dot(a, b):
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]


def _unit(a):
    s = hypot(*a)
    if not s or not isfinite(s):
        raise ValueError("degenerate direction")
    return [x/s for x in a]


def _vector(v, n, low, high):
    if (not isinstance(v, (list, tuple)) or len(v) != n or
            any(type(x) not in (int, float) or not low <= x <= high for x in v)):
        raise ValueError("invalid vector")


class ThicknessError(ValueError):
    def __init__(self, part, station, measured, limit):
        self.part, self.station = part, station
        self.measured, self.limit = measured, limit
        super().__init__(f"thickness part={part} station={station} measured={measured!r} limit={limit!r}")


def preflight(plan):
    """Validate all stations before allocating a mesh. Return D in metres."""
    if not isinstance(plan, dict) or not isinstance(plan.get("parts"), list) or not plan["parts"]:
        raise ValueError("expected nonempty Plan")
    seen = set()
    lo, hi = [float("inf")]*3, [-float("inf")]*3
    diameter = 0.
    for p in plan["parts"]:
        if not isinstance(p, dict) or not {"id", "points", "parent", "radii", "color"} <= p.keys():
            raise ValueError("missing part data")
        name, parent = p["id"], p["parent"]
        if (not isinstance(name, str) or not name or name in seen or
                parent is not None and (not isinstance(parent, str) or parent not in seen)):
            raise ValueError("part hierarchy")
        seen.add(name)
        _vector(p["color"], 4, 0, 1)
        if "up" in p:
            _vector(p["up"], 3, -1e9, 1e9)
            _unit(p["up"])
        if (not isinstance(p["points"], list) or not isinstance(p["radii"], list)
                or len(p["points"]) < 2 or len(p["points"]) != len(p["radii"])):
            raise ValueError("station count")
        for j, (point, r) in enumerate(zip(p["points"], p["radii"])):
            _vector(point, 3, -1e9, 1e9)
            _vector(r, 2, -1e9, 1e9)
            if j and not any(_sub(point, p["points"][j-1])):
                raise ValueError(f"zero segment part={name} station={j}")
            for i, x in enumerate(point):
                lo[i] = min(lo[i], x)
                hi[i] = max(hi[i], x)
            diameter = max(diameter, 2*max(r))
    D = max(diameter, *_sub(hi, lo))
    limit = max(.00002, .00002*D)
    for p in plan["parts"]:
        for j, r in enumerate(p["radii"]):
            measured = 2*min(r)
            if measured < limit:
                raise ThicknessError(p["id"], j, measured, limit)
    return D


_XYZ = Struct("<fff")


def angle_normals(positions, indices):
    """One unit normal per welded vertex before any UV duplication."""
    if not indices or len(indices) % 3:
        raise ValueError("triangle indices")
    acc = [[0.,0.,0.] for _ in positions]
    for i in range(0, len(indices), 3):
        a,b,c = indices[i:i+3]
        if min(a,b,c) < 0 or max(a,b,c) >= len(positions):
            raise ValueError("vertex index")
        x,y,z = positions[a],positions[b],positions[c]
        ab,ac,bc = _sub(y,x),_sub(z,x),_sub(z,y)
        n = _cross(ab,ac)
        area = hypot(*n)
        if not area or not isfinite(area):
            raise ValueError(f"degenerate triangle={i//3}")
        for vertex, dot in ((a,_dot(ab,ac)), (b,-_dot(ab,bc)), (c,_dot(ac,bc))):
            scale = atan2(area, dot)/area
            v = acc[vertex]
            v[0] += n[0]*scale
            v[1] += n[1]*scale
            v[2] += n[2]*scale
    return [_unit(v) for v in acc]


def _cap(section, neighbor, sign, length):
    """Parallel inward offsets below the minimum radius of curvature.

    Revolve a tangent arc from the side to a smaller planar disk.
    The extra rings are indexed just like station loops for the joiner.
    """
    u,v,t = section["frame"]
    a,b = section["radii"]
    center = section["center"]
    # The side of a taper may already approach a disk. Continue the
    # shallowest inward generator instead of restarting along the axis.
    # Bound the start angle to keep four arcs distinct after float32.
    span = hypot(*_sub(center,neighbor["center"]))
    # Restrict the fillet to the scale of its own terminal segment.
    # A long host with short intervals can otherwise engulf nearby
    # lateral branch sections well beyond the last station.
    depth = min(.45*min(a,b)**2/max(a,b), .09*min(a,b,span), .035*length)
    slope = min(x-y for x,y in zip(neighbor["radii"],section["radii"]))
    start = min(pi*3/8,atan2(max(0.,slope),span))
    directions = []
    for p in section["points"]:
        d = _sub(p,center)
        x,y = _dot(d,u)/(a*a), _dot(d,v)/(b*b)
        directions.append(_unit([x*s+y*w for s,w in zip(u,v)]))
    rings = []
    for j in range(1,5):
        theta = start + j*(pi/2-start)/4
        inset = depth*(cos(start)-cos(theta))
        offset = sign*depth*(sin(theta)-sin(start))
        rings.append([tuple(x+offset*w-inset*r for x,w,r in zip(p,t,n))
                      for p,n in zip(section["points"],directions)])
    return rings, [x+sign*depth*(1-sin(start))*w for x,w in zip(center,t)]


def _contacts(plan):
    """Distinguish a free end from a shared origin and a shallow side socket."""
    parts = {p["id"]:p for p in plan["parts"]}
    ends, sockets = {}, {}
    for part in plan["parts"]:
        parent = part["parent"]
        if parent is None:
            continue
        axis = parts[parent]["points"]
        start = part["points"][0]
        if start == axis[0] or start == axis[-1]:
            ends.setdefault((parent,start==axis[0]),[]).append(part["id"])
        elif len(part["points"]) == 2:
            delta = _sub(part["points"][1],start)
            clearance = min(hypot(*_cross(_sub(x,start),_unit(delta))) for x in (axis[0],axis[-1]))
            if (hypot(*delta) <= 2*hypot(*part["radii"][0])
                    and clearance > max(part["radii"][0])):
                sockets.setdefault(parent,[]).append(part)
    shared = [k for group in ends.values() if len(group)>1 for k in group]
    return sockets,shared


def _sample_sockets(part, slices, sockets):
    """Subdivide the host over each footprint in the transported basis."""
    from . import sections
    basis = sections.frames(part)
    p = part["points"]
    samples = {s["station"]:s for s in slices}
    # Recover the common angular partition of this part from its first
    # ring, including nonuniform steps at the tips of flat ellipses.
    first = slices[0]
    directions = [tuple(_dot(_sub(x,p[0]),d)/r for d,r in
                        zip(basis[0],part["radii"][0])) for x in first["points"]]
    for child in sockets:
        x = child["points"][0]
        radius = max(child["radii"][0])
        for i,(a,b) in enumerate(zip(p,p[1:])):
            delta = _sub(b,a)
            length = hypot(*delta)
            t = _dot(_sub(x,a),delta)/length**2
            c = [u+t*v for u,v in zip(a,delta)]
            if hypot(*_sub(x,c)) > max(*part["radii"][i],*part["radii"][i+1])+radius:
                continue
            for j in range(-5,6):
                f = t + j*radius/(2*length)
                if not 0 < f < 1 or any(abs(v-i-f)<1e-6 for v in samples):
                    continue
                center,r,frame = sections.sample(part,i,f,basis)
                u,v,_ = frame
                points = [tuple(o+r[0]*dx*s+r[1]*dy*w for o,s,w in zip(center,u,v))
                          for dx,dy in directions]
                samples[i+f] = dict(station=i+f,center=center,radii=r,frame=frame,points=points)
    return [samples[k] for k in sorted(samples)]


def _seat_socket(rows, child):
    """Roll the near wall into the opening along the branch direction.

    Only a partial emergence admits a socket. A genuinely buried tip
    stays buried. The far sheet and the source plan stay unchanged.
    """
    from . import sections
    base,end = child["points"]
    u,v,w = sections.frames(child)[0]
    a,b = child["radii"][0]
    length = hypot(*_sub(end,base))
    nearby = []
    for row in rows:
        for i,p in enumerate(row["points"]):
            d = _sub(p,base)
            h = _dot(w,d)
            if h <= 0:
                continue
            r = hypot(_dot(u,d)/a,_dot(v,d)/b)
            if r < 3:
                nearby.append((row,i,r,h))
    if not any(r < 1 and h < length for _,_,r,h in nearby):
        return
    for row,i,r,h in nearby:
        t = min(1.,max(0.,(r-1.125)/1.875))
        relief = h*(1-t*t*(3-2*t))
        row["points"][i] = tuple(x-relief*y for x,y in zip(row["points"][i],w))


def _bevel_root(slices,host,bottom):
    """Stop the buried tool at the host end plane, not beyond its disk.

    A slant ring at a shared base otherwise punches the rear surface as
    well as the side. Intersect each generator with the same host plane.
    Only bevel when every new point lies inside the parent end disk.
    """
    from . import sections
    first = slices[0]
    start = first["center"]
    index = 0 if tuple(host["points"][0]) == tuple(start) else -1
    u,v,t = sections.frames(host)[index]
    if index == -1:
        t = tuple(-x for x in t)
    a,b = host["radii"][index]
    w = first["frame"][2]
    cosine = _dot(t,w)
    if cosine <= 0:
        return
    points = []
    for p in first["points"]:
        distance = _dot(_sub(start,p),t)/cosine
        q = tuple(x+distance*y for x,y in zip(p,w))
        d = _sub(q,start)
        if hypot(_dot(d,u)/a,_dot(d,v)/b) >= 1:
            return
        points.append(q)
    # Move the corresponding fillet columns together. The central
    # cap pole already lies on the generator through the axis.
    for row in bottom:
        row[:] = [tuple(x+(y-z) for x,y,z in zip(p,q,o))
                  for p,q,o in zip(row,points,first["points"])]
    first["points"] = points


def _bounds(points):
    return tuple((min(axis),max(axis)) for axis in zip(*points))


def _common(a,b):
    if (a[0][0]>b[0][1] or a[0][1]<b[0][0] or
            a[1][0]>b[1][1] or a[1][1]<b[1][0] or
            a[2][0]>b[2][1] or a[2][1]<b[2][0]):
        return None
    return tuple((max(x,u),min(y,v)) for (x,y),(u,v) in zip(a,b))


def plan_groups(plan,surface):
    """Broad phase on uncut solids, never on a previously trimmed rim.

    Any crossing of two holes on one support must lie in overlapping
    sweep slabs AND on an original triangle of that support. Testing
    that triple intersection avoids merging distant holes whose chart
    cuts merely touch the same long facet. The exact trace is C7's.
    """
    rings,points = surface["rings"],surface["positions"]
    children,order = {},{}
    for i,part in enumerate(plan["parts"]):
        name,parent = part["id"],part["parent"]
        if name in order or (parent is not None and parent not in order):
            raise ValueError("invalid active hierarchy")
        order[name] = i
        if parent is not None:
            children.setdefault(parent,[]).append(name)
    if set(rings)!=set(order) or set(surface["face_parts"])!=set(order):
        raise ValueError("stale active sweeps")
    if len(surface["indices"])!=3*len(surface["face_parts"]):
        raise ValueError("misaligned sweep ownership")
    hosts = {k:[] for k,v in children.items() if len(v)>1}
    if not hosts:
        return []
    ids = surface["indices"]
    for i,owner in enumerate(surface["face_parts"]):
        if owner in hosts:
            hosts[owner].append(_bounds(points[k] for k in ids[3*i:3*i+3]))
    groups = []
    for host,facets in hosts.items():
        labels = {k:k for k in children[host]}

        def root(k):
            while labels[k]!=k:
                labels[k] = labels[labels[k]]
                k = labels[k]
            return k

        # Every side triangle lies in the box of two consecutive rings.
        # Include the fan poles explicitly for offset terminal bevels.
        slabs = []
        ends = {}
        for k in children[host]:
            rows = rings[k]
            for a,b in zip(rows,rows[1:]):
                slabs.append((_bounds(points[j] for j in a+b),k))
            pole = rows[-1][-1]+1
            for row,center in ((rows[0],pole),(rows[-1],pole+1)):
                slabs.append((_bounds(points[j] for j in [*row,center]),k))
            p = plan["parts"][order[k]]["points"][0]
            axis = plan["parts"][order[host]]["points"]
            if p==axis[0] or p==axis[-1]:
                key = p==axis[0]
                labels[root(k)] = root(ends.setdefault(key,k))

        # Sweep the widest dimension of the combined support.
        dim = max(range(3),key=lambda j:max(s[j][1] for s,_ in slabs)-
                                        min(s[j][0] for s,_ in slabs))
        active = []
        for box,k in sorted(slabs,key=lambda e:e[0][dim][0]):
            active = [(b,t) for b,t in active if b[dim][1]>=box[dim][0]]
            for b,t in active:
                if k==t or root(k)==root(t):
                    continue
                overlap = _common(box,b)
                if overlap and any(_common(overlap,f) for f in facets):
                    labels[root(k)] = root(t)
            active.append((box,k))
        members = {}
        for k in children[host]:
            members.setdefault(root(k),[]).append(k)
        groups.extend(g for g in members.values() if len(g)>1)
    return sorted(groups,key=lambda g:order[g[0]])


def sweeps(plan, *, slots=None):
    """C7 input only. These individually capped tools are never exported."""
    preflight(plan)
    if slots is not None:
        # Membership is decided upstream. This layer can reject stale
        # sidecars but must never add, prune or rescale a missing slot.
        names = {p["id"] for p in plan["parts"]}
        if (not isinstance(slots,dict) or set(slots)!=names or
                any(not isinstance(s,str) or not s for s in slots.values()) or
                len(set(slots.values()))!=len(names)):
            raise ValueError("invalid active slots")
    from . import sections
    sections.validate(plan)
    positions, colors, indices, sources, rings = [], [], [], [], {}
    sockets,shared = _contacts(plan)
    by_id = {p['id']:p for p in plan['parts']}
    hosts = {p["parent"] for p in plan["parts"] if p["parent"] is not None}
    for part in plan["parts"]:
        name = part["id"]
        slices = sections.rings(part)
        if name in sockets:
            slices = _sample_sockets(part,slices,sockets[name])
        # A lateral collar changes the tangent plane across the mouth.
        # Bisect each host arc on its ellipse to resolve this curvature.
        if name in hosts:
            for row in slices:
                center = row["center"]
                u,v,_ = row["frame"]
                a,b = row["radii"]
                pts = row["points"]
                refined = []
                for i,p in enumerate(pts):
                    q = pts[(i+1)%len(pts)]
                    d = [x+y-2*z for x,y,z in zip(p,q,center)]
                    norm = hypot(_dot(d,u)/a,_dot(d,v)/b)
                    refined.extend((p,tuple(x+y/norm for x,y in zip(center,d))))
                row["points"] = refined
        length = sum(hypot(*_sub(a,b)) for a,b in zip(part["points"],part["points"][1:]))
        bottom, start = _cap(slices[0], slices[1], -1, length)
        top, end = _cap(slices[-1], slices[-2], 1, length)
        if name in shared:
            _bevel_root(slices,by_id[part["parent"]],bottom)
        for child in sockets.get(name,()):
            _seat_socket(slices,child)
        loops = rings[name] = []
        first = len(positions)
        offset = len(indices)
        for points in bottom[::-1] + [s["points"] for s in slices] + top:
            current = list(range(len(positions), len(positions)+len(points)))
            positions.extend(map(list,points))
            if loops:
                prev = loops[-1]
                if len(prev) != len(current):
                    raise ValueError(f"section correspondence part={name}")
                for j,b in enumerate(prev):
                    a,c,d = prev[j-1], current[j], current[j-1]
                    indices.extend((a,b,c,a,c,d))
            loops.append(current)
        for ring, pole in ((loops[0][::-1],start),(loops[-1],end)):
            center = len(positions)
            positions.append(pole)
            for j,b in enumerate(ring):
                indices.extend((center,ring[j-1],b))
        colors.extend([list(part["color"]) for _ in range(len(positions)-first)])
        sources.extend([name]*((len(indices)-offset)//3))
    surface = dict(positions=positions, colors=colors, indices=indices, face_parts=sources,
                rings=rings, shared_ends=shared, attachments=[], sharp_edges=[])
    surface["contact_groups"] = plan_groups(plan,surface)
    return surface


def _check_boundaries(indices, sources, joins, parts, size):
    """Reject open seams, false loops, split patches and detached roots."""
    # Pack undirected endpoints into one integer. A negative value
    # marks an already paired edge, including within a single patch.
    edges, seams = {}, {}
    labels = list(range(len(sources)))

    def find(i):
        while i != labels[i]:
            labels[i] = labels[labels[i]]
            i = labels[i]
        return i

    for j in joins:
        a,b,loop = j["child"],j["parent"],j["loop"]
        if (a not in parts or b not in parts or a == b or
                not (parts[a] == b or parts[a] is parts[b] is None) or
                len(loop) < 3 or len(set(loop)) != len(loop)):
            raise ValueError("invalid loop")
        for i,x in enumerate(loop):
            y = loop[i-1]
            k = min(x,y)*size+max(x,y)
            if k in seams or not 0 <= x < size:
                raise ValueError("overlapping or invalid seam")
            seams[k] = (a,b)
    for i,owner in enumerate(sources):
        a,b,c = indices[i*3:i*3+3]
        if min(a,b,c) < 0 or max(a,b,c) >= size:
            raise ValueError("vertex index")
        for x,y in ((a,b),(b,c),(c,a)):
            k = min(x,y)*size+max(x,y)
            old = edges.get(k)
            if old is None:
                edges[k] = 2*i+int(x<y)
            else:
                if old < 0 or old%2 == int(x<y):
                    raise ValueError(f"nonmanifold or reversed edge part={owner}")
                edges[k] = -1
                other = sources[old//2]
                if owner == other:
                    labels[find(i)] = find(old//2)
                elif seams.pop(k,None) not in ((owner,other),(other,owner)):
                    raise ValueError(f"unmapped boundary part={owner}")
    if seams or any(v != -1 for v in edges.values()):
        raise ValueError("open surface or unused seam")
    if len({find(i) for i in range(len(sources))}) != len(parts):
        raise ValueError("split source patch")
    linked = {p:set() for p in parts}
    for join in joins:
        x,y = join["child"],join["parent"]
        linked[x].add(y)
        linked[y].add(x)
    todo,visited = [next(iter(parts))],set()
    while todo:
        key = todo.pop()
        visited.add(key)
        todo.extend(linked[key]-visited)
    if len(visited) != len(parts):
        raise ValueError("detached root")


def _condition(surface):
    """Retriangulate near-collinear ears before the float32 conversion.

    Clipping a long facet can leave three virtually collinear hits on
    one source. Flip an internal diagonal only within that source and
    only if the new pair has positive projected areas and better shape.
    The indexed seam and every vertex remain fixed.
    """
    ids, owners = surface["indices"],surface["face_parts"]
    pos = surface["positions"]
    packed = [_XYZ.unpack(_XYZ.pack(*p)) for p in pos]

    def normal(points,a,b,c):
        return _cross(_sub(points[b],points[a]),_sub(points[c],points[a]))

    def quality(a,b,c):
        x,y,z = packed[a],packed[b],packed[c]
        d,e,f = _sub(y,x),_sub(z,x),_sub(z,y)
        return hypot(*_cross(d,e))/max(_dot(d,d),_dot(e,e),_dot(f,f),1e-300)

    candidates = []
    inverted = False
    for i in range(0,len(ids),3):
        tri = ids[i:i+3]
        changed = _dot(normal(pos,*tri),normal(packed,*tri)) <= 0
        if changed or quality(*tri)<1e-3:
            candidates.append(i)
        inverted |= changed
    if not inverted:
        return

    def edges(i):
        a,b,c = ids[i:i+3]
        return ((a,b,c),(b,c,a),(c,a,b))

    adj = {(x,y):(i,z) for i in range(0,len(ids),3) for x,y,z in edges(i)}
    for i in candidates:
        best = None
        for a,b,c in edges(i):
            if (b,a) not in adj:
                continue
            j,d = adj[b,a]
            if owners[i//3]!=owners[j//3] or (c,d) in adj or (d,c) in adj:
                continue
            n = normal(pos,a,b,c)
            m = normal(pos,b,a,d)
            ref = [x+y for x,y in zip(n,m)]
            left,right = (c,d,b),(d,c,a)
            if min(_dot(ref,normal(packed,*t)) for t in (left,right)) <= 0:
                continue
            score = min(quality(*left),quality(*right))
            if score <= min(quality(a,b,c),quality(b,a,d)):
                continue
            if best is None or score>best[0]:
                best = score,j,left,right
        if best:
            _,j,left,right = best
            for k in (i,j):
                for x,y,_ in edges(k):
                    del adj[x,y]
            ids[i:i+3],ids[j:j+3] = left,right
            for k in (i,j):
                for x,y,z in edges(k):
                    adj[x,y] = k,z
    return True


def _align_terminals(plan,surface):
    """Match complete terminal loops, preserving directed boundary edges."""
    from .junctions import bridge
    parts = {p["id"]:p for p in plan["parts"]}
    pos,ids = surface["positions"],surface["indices"]
    by_owner = {}
    for i,k in enumerate(surface["face_parts"]):
        by_owner.setdefault(k,[]).append(i)
    for seam in surface["attachments"]:
        child,parent = seam["child"],seam["parent"]
        origin = parts[child]["points"][0]
        axis = parts[parent]["points"]
        if origin!=axis[0] and origin!=axis[-1]:
            continue
        a = seam["boundary"]
        keys = set(a)
        n = len(a)
        fs = [i for i in by_owner[child] if any(j in keys for j in ids[3*i:3*i+3])]
        if len(fs)!=2*n:
            continue
        nxt = {}
        for i in fs:
            tri = ids[3*i:3*i+3]
            for j,x in enumerate(tri):
                y = tri[j-1]
                if x not in keys and y not in keys:
                    nxt[x] = y
        if len(nxt)!=n or set(nxt.values())!=set(nxt):
            continue
        b = [min(nxt)]
        for _ in range(n-1):
            b.append(nxt[b[-1]])
        if len(set(b))!=n or nxt[b[-1]]!=b[0]:
            raise ValueError("invalid terminal correspondence")
        # A perpendicular end ring can overhang the first child band at
        # an elbow. Transport into the common miter plane about the same
        # station centre, retaining each radial distance.
        u = _unit(_sub(origin,axis[1] if origin==axis[0] else axis[-2]))
        v = _unit(_sub(parts[child]["points"][1],origin))
        # The operation is only defined on an intact planar terminal
        # ring. Intersections trimmed into several contours belong to C7.
        if any(abs(_dot(_sub(pos[x],origin),u))>1e-10*hypot(*_sub(pos[x],origin)) for x in a):
            continue
        tangent = _unit([p+q for p,q in zip(u,v)])
        cross = _cross(u,tangent)
        sine = hypot(*cross)
        if sine>1e-12:
            normal = _unit(cross)
            cosine = _dot(u,tangent)
            for x in a:
                r = _sub(pos[x],origin)
                w = _cross(normal,r)
                t = _dot(normal,r)*(1-cosine)
                pos[x] = [o+c*cosine+d*sine+h*t for o,c,d,h in zip(origin,r,w,normal)]

        def cost(i):
            return sum(sum((p-q)**2 for p,q in zip(pos[a[(j+i)%n]],pos[x])) for j,x in enumerate(b))
        best = min(range(n),key=cost)
        _,triangles = bridge(pos,a[best:]+a[:best],b)
        for j,i in enumerate(fs):
            ids[3*i:3*i+3] = triangles[3*j:3*j+3]


def _fair_diagonals(plan,surface):
    """Retile interior hinge pairs without moving section or seam vertices."""
    ids = surface["indices"]
    owners = surface["face_parts"]
    pos = [_XYZ.unpack(_XYZ.pack(*x)) for x in surface["positions"]]
    from . import sections
    parts = {p["id"]:p for p in plan["parts"]}
    planes = {}
    def safe(owner,quad):
        # Both triangulations fit inside the four-corner convex hull.
        # Reject if it can meet any actual design section ray or endpoint
        # axis. Keep the existing witnesses fixed, including missing hits.
        if owner not in planes:
            p = parts[owner]
            basis = sections.frames(p)
            last = 2*(len(basis)-1)
            rows = []
            for k in range(last+1):
                i = min(k//2,last//2-1)
                center,radii,frame = sections.sample(p,i,k*.5-i,basis)
                rows.append((center,frame,k in (0,last),2**-20*max(map(abs,(*center,*radii)))))
            planes[owner] = rows
        for center,frame,end,eps in planes[owner]:
            rel = [_sub(pos[x],center) for x in quad]
            def spans(n):
                dots = [_dot(n,r) for r in rel]
                return min(dots)<=eps and max(dots)>=-eps
            u,v,t = frame
            if spans(t) and (spans(u) or spans(v)) or end and spans(u) and spans(v):
                return False
        return True
    limits = {p["id"]:.05*min(min(r) for r in p["radii"]) for p in plan["parts"]}
    faces = list(zip(*[iter(ids)]*3))

    def normal(t):
        a,b,c = (pos[v] for v in t)
        return _cross(_sub(b,a),_sub(c,a))

    def sides(t):
        a,b,c = t
        return ((a,b,c),(b,c,a),(c,a,b))

    def shape(t,n):
        return hypot(*n)/max(hypot(*_sub(pos[x],pos[y]))**2 for x,y,_ in sides(t))

    area = [normal(t) for t in faces]
    unit = [_unit(n) for n in area]
    adj = {}
    cutoff = cos(pi/6)
    for i,t in enumerate(faces):
        for x,y,z in sides(t):
            if (x,y) in adj:
                raise ValueError("duplicate directed hinge")
            adj[x,y] = i,z
    if any((y,x) not in adj for x,y in adj):
        raise ValueError("open hinge")
    changed = 0
    for i in range(len(faces)):
        for a,b,c in sides(faces[i]):
            j,d = adj[b,a]
            if j<=i or owners[i]!=owners[j] or (c,d) in adj or c==d:
                continue
            if _dot(unit[i],unit[j])>=cutoff and all(
                    _dot(unit[k],unit[adj[x,y][0]])>=cutoff
                    for k,x,y in ((i,c,b),(i,a,c),(j,d,a),(j,b,d))):
                continue
            # The replacement stays within a thin slab of both old
            # planes, even at the opposite corners. No new sample is
            # introduced on the original or replacement diagonal.
            if max(abs(_dot(unit[i],_sub(pos[d],pos[a]))),
                   abs(_dot(unit[j],_sub(pos[c],pos[a]))))>limits[owners[i]]:
                continue
            left,right = (c,d,b),(d,c,a)
            u,v = normal(left),normal(right)
            if min(_dot(n,unit[k]) for n in (u,v) for k in (i,j))<=0:
                continue
            if min(shape(left,u),shape(right,v))<min(.15,*(shape(faces[k],area[k]) for k in (i,j))):
                continue
            # Compare all five dihedrals, including neighbours across
            # owner boundaries. The outside edge order is b-c,c-a,a-d,d-b.
            outside = [unit[adj[x,y][0]] for x,y in ((c,b),(a,c),(d,a),(b,d))]
            old,new = (unit[i],unit[j]),(_unit(u),_unit(v))
            def cost(pair,order):
                dots = [_dot(*pair)]+[_dot(n,pair[k]) for n,k in zip(outside,order)]
                return min(dots),sum(t<cutoff for t in dots),sum(max(0.,cutoff-t)**2 for t in dots)
            before = cost(old,(0,0,1,1))
            after = cost(new,(0,1,1,0))
            if after[0]<before[0] or after[1]>before[1] or after[2]>=before[2]:
                continue
            if not safe(owners[i],(a,b,c,d)):
                continue
            for k in (i,j):
                for x,y,_ in sides(faces[k]):
                    del adj[x,y]
            for k,t,n,w in ((i,left,u,new[0]),(j,right,v,new[1])):
                faces[k],area[k],unit[k] = t,n,w
                ids[3*k:3*k+3] = t
                for x,y,z in sides(t):
                    adj[x,y] = k,z
            changed += 1
            break
    return changed


def repair_orientation(plan,surface):
    """Repair sharp folds in a small welded neighbourhood, before UVs.

    Evaluate each move on packed geometry. Minimize the count of
    vertices with a back-facing corner. A boundary vertex moves once for both owners.
    """
    ids = surface["indices"]
    faces = list(zip(*[iter(ids)]*3))
    pos = [list(_XYZ.unpack(_XYZ.pack(*p))) for p in surface["positions"]]
    incidence = [[] for _ in pos]
    partners = {}
    adjacent = [[] for _ in faces]
    parts = {p["id"]:p for p in plan["parts"]}
    evaluated = set()
    limits = [float("inf")]*len(pos)
    for i,(a,b,c) in enumerate(faces):
        for x,y in ((a,b),(b,c),(c,a)):
            incidence[x].append(i)
            j = partners.pop((y,x),None)
            if j is None:
                partners[x,y] = i
            else:
                adjacent[j].append(i)
                adjacent[i].append(j)
    if partners:
        raise ValueError("unpaired hinge")

    def face(i):
        a,b,c = (pos[j] for j in faces[i])
        return _unit(_cross(_sub(b,a),_sub(c,a)))

    units = [face(i) for i in range(len(faces))]
    def corner(x):
        total = [0.,0.,0.]
        for i in incidence[x]:
            tri = faces[i]
            k = tri.index(x)
            u = _sub(pos[tri[k-1]],pos[x])
            v = _sub(pos[tri[k-2]],pos[x])
            w = atan2(hypot(*_cross(u,v)),_dot(u,v))
            for j in range(3):
                total[j] += units[i][j]*w
        return _unit(total)

    def agreement(x):
        n = corner(x)
        return min(_dot(n,units[i]) for i in incidence[x])

    cutoff = cos(pi/6)
    initial = pos[:]
    for _ in range(7):
        bad = {x for x in range(len(pos)) if agreement(x)<=0}
        if not bad:
            break
        changed = False
        for x in sorted({k for j in bad for i in incidence[j] for k in faces[i]}):
            if x not in evaluated:
                for label in sorted({surface["face_parts"][i] for i in incidence[x]}):
                    p = parts[label]
                    station = min(range(len(p["points"])),
                                  key=lambda j:hypot(*_sub(initial[x],p["points"][j])))
                    limits[x] = min(limits[x],.12*min(p["radii"][station]))
                evaluated.add(x)
            local = incidence[x]
            vertices = sorted({j for i in local for j in faces[i]})
            edges = sorted({(min(i,j),max(i,j)) for i in local for j in adjacent[i]})

            def score():
                dots = [agreement(k) for k in vertices]
                folds = [max(0.,cutoff-_dot(units[i],units[j])) for i,j in edges]
                return (sum(d<=0 for d in dots),
                        sum(min(0.,d-.05)**2 for d in dots),sum(d*d for d in folds))

            best = score()
            if not best[0]:
                continue
            old = winner = pos[x]
            baseline = [units[i] for i in local]
            center = [sum(pos[j][k] for j in vertices)/len(vertices) for k in range(3)]
            direction = _sub(center,old)
            length = hypot(*direction)
            if not length:
                continue
            fine = min(hypot(*_sub(pos[v],old)) for v in vertices if v!=x)
            scale = min(limits[x],.35*length)
            candidates = [(direction,d/length) for d in (scale,.25*scale,.05*scale,.25*fine)]
            for normal in baseline:
                candidates.extend(((normal,.25*fine),(normal,-.25*fine)))
            for axis in ((1,0,0),(0,1,0),(0,0,1)):
                for t in (.1,.4):
                    candidates.extend(((axis,t*limits[x]),(axis,-t*limits[x])))
            for vector,d in candidates:
                q = [a+d*b for a,b in zip(old,vector)]
                q = list(_XYZ.unpack(_XYZ.pack(*q)))
                if hypot(*_sub(q,initial[x]))>limits[x]:
                    continue
                pos[x] = q
                try:
                    newer = [face(i) for i in local]
                    if any(_dot(a,b)<=0 for a,b in zip(newer,baseline)):
                        continue
                    for i,n in zip(local,newer):
                        units[i] = n
                    value = score()
                    if value < best:
                        best,winner = value,pos[x]
                except ValueError:
                    continue
            pos[x] = winner
            for i in local:
                units[i] = face(i)
            changed |= winner!=old
        if not changed:
            break
    surface["positions"] = pos


def _round_seams(plan,surface):
    """Round creased welds only. Measure before any UV duplication."""
    from . import fillets
    edges = {}
    for link in surface["attachments"]:
        ring = link["boundary"]
        for i,x in enumerate(ring):
            y = ring[i-1]
            key = min(x,y),max(x,y)
            if key in edges:
                raise ValueError("duplicate collar edge")
            edges[key] = []
    pos = surface["positions"]
    for tri in zip(*[iter(surface["indices"])]*3,strict=True):
        for i,x in enumerate(tri):
            y = tri[i-1]
            key = min(x,y),max(x,y)
            if key in edges:
                a,b,c = (pos[j] for j in tri)
                edges[key].append(_unit(_cross(_sub(b,a),_sub(c,a))))
    if any(len(pair)!=2 for pair in edges.values()):
        raise ValueError("unpaired collar edge")
    if any(_dot(a,b)<cos(pi/6) for a,b in edges.values()):
        refined = fillets.round_joins(plan,surface)
        # New spokes can introduce a back-facing corner even if each
        # individual strip keeps its original projected orientation.
        # Repair packed geometry, never alter normals in isolation.
        repair_orientation(plan,refined)
        return refined
    return surface


def finish(plan, surface):
    """Finalize a stitched indexed solid before material and UV splitting."""
    ids = surface["indices"]
    sources = surface["face_parts"]
    parts = {p["id"]:p["parent"] for p in plan["parts"]}
    if len(ids) != 3*len(sources) or set(sources) != set(parts):
        raise ValueError("incomplete part map")
    positions = [list(_XYZ.unpack(_XYZ.pack(*p))) for p in surface["positions"]]
    if len(positions) != len(surface["colors"]) or len(set(map(tuple,positions))) != len(positions):
        raise ValueError("invalid or duplicate welded vertex")
    joins = [dict(child=j["child"],parent=j["parent"],loop=list(j["boundary"]))
             for j in surface["attachments"]]
    links = {(j["child"],j["parent"]) for j in joins}
    if not {(child,parent) for child,parent in parts.items() if parent is not None} <= links:
        raise ValueError("incomplete attachment map")
    _check_boundaries(ids,sources,joins,parts,len(positions))
    # Paired edges alone do not rule out a consistently inside-out shell.
    # Translate near the geometry to condition the signed volume sum.
    ref = positions[0]
    xyz = [_sub(p,ref) for p in positions]
    if fsum(_dot(xyz[a],_cross(xyz[b],xyz[c])) for a,b,c in zip(*[iter(ids)]*3))<=0:
        raise ValueError("inward or flat shell")
    if surface.get("sharp_edges"):
        raise ValueError("unregistered sharp edge")
    return dict(positions=positions, indices=ids, colors=surface["colors"],
                normals=angle_normals(positions,ids), faceParts=sources, joins=joins,
                sharpEdges=[], face_parts=sources, attachments=surface["attachments"],
                sharp_edges=[])


def build(plan, *, slots=None):
    surface = sweeps(plan,slots=slots)
    if len(plan["parts"]) > 1:
        from . import junctions
        if not callable(getattr(junctions,"stitch",None)):
            raise ValueError("C7 stitch unavailable")
        surface = junctions.stitch(plan, surface)
        _align_terminals(plan,surface)
        for _ in range(3):
            if not _condition(surface):
                break
        _fair_diagonals(plan,surface)
        repair_orientation(plan,surface)
        surface = _round_seams(plan,surface)
    return finish(plan, surface)
