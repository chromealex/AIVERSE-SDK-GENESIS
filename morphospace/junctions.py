"""Local junctions on immutable offline sweeps. Units are metres.
GPU-TWIN: exempt — offline asset preparation from one ECS snapshot.
"""
from math import dist, hypot, isfinite
from struct import Struct


def blend(a, b, radius):
    """Polynomial union; the returned derivative also blends attributes."""
    if not all(map(isfinite, (a, b, radius))) or radius <= 0:
        raise ValueError("invalid contact")
    if a-b >= radius:
        return b, 1.
    if b-a >= radius:
        return a, 0.
    h = .5 + .5*((a-b)/radius)
    return (1-h)*a + h*b - radius*h*(1-h), h


def _sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def _cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def _dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def _xyz(p):
    if len(p) != 3 or not all(map(isfinite, p)):
        raise ValueError("invalid join coordinate")
    return p


def _arc(points):
    values = [0.]
    for a,b in zip(points, points[1:]+points[:1]):
        values.append(values[-1]+dist(a,b))
    return [s/values[-1] for s in values]


def _zip(a, b, xyz):
    # Monotone arc sweep. On equal events choose the shorter diagonal.
    m,n = len(a),len(b)
    if n==m:
        for i in range(n):
            p,q,r,s = a[i-1],b[i-1],a[i],b[i]
            if dist(xyz[p],xyz[s])<=dist(xyz[q],xyz[r]):
                yield p,r,s
                yield p,s,q
            else:
                yield p,r,q
                yield r,s,q
        return
    u,v = _arc([xyz[k] for k in a]),_arc([xyz[k] for k in b])
    i = j = 0
    while i<m or j<n:
        p,q = a[i%m], b[j%n]
        r,s = a[(i+1)%m], b[(j+1)%n]
        if j==n or (i<m and (u[i+1]<v[j+1] or
                            (u[i+1]==v[j+1] and dist(xyz[r],xyz[q])<=dist(xyz[p],xyz[s])))):
            yield p,r,q
            i += 1
        else:
            yield p,s,q
            j += 1


_f32 = Struct("<fff")


def _packed(p):
    try:
        return _xyz(_f32.unpack(_f32.pack(*_xyz(p))))
    except (OverflowError, TypeError) as exc:
        raise ValueError("invalid float32 junction") from exc


def bridge(positions, outer, inner, *, tangents=None, steps=4):
    """Annulus with oriented rim outer and reversed rim inner, no end disks."""
    a,b = list(outer),list(inner)
    start = len(positions)
    if (min(len(a),len(b))<3 or any(type(i)!=int or not 0<=i<start for i in a+b)
            or len(set(a+b)) != len(a)+len(b)):
        raise ValueError("invalid rims")
    xyz = {i:_packed(positions[i]) for i in a+b}
    extra,faces = [],[]
    last = a
    if tangents is not None:
        if (len(a)!=len(b) or len(tangents)!=2 or any(len(side)!=len(a) for side in tangents)
                or type(steps)!=int or not 2<=steps<=128):
            raise ValueError("invalid collar sampling")
        for j in range(1,steps):
            t = j/steps
            h = t*t*(3-2*t)
            row = []
            for i,k,u,v in zip(a,b,*tangents):
                p = [(1-h)*x+h*y+t*(1-t)*((1-t)*dx-t*dy)
                     for x,y,dx,dy in zip(positions[i],positions[k],_xyz(u),_xyz(v))]
                index = start+len(extra)
                row.append(index)
                xyz[index] = _packed(p)
                extra.append(p)
            faces.extend(_zip(last,row,xyz))
            last = row
    if len(set(xyz.values())) != len(xyz):
        raise ValueError("coincident float32 junction")
    faces.extend(_zip(last,b,xyz))
    for i,j,k in faces:
        if not hypot(*_cross(_sub(xyz[j],xyz[i]),_sub(xyz[k],xyz[i]))):
            raise ValueError("collapsed float32 junction")
    return extra,[i for f in faces for i in f]


def build(plan, frames_by_id):
    """Nearest host station interval, parametric contact and local length scale."""
    seen, proposals = {}, []
    for part in plan["parts"]:
        name, parent = part["id"],part["parent"]
        if name in seen or name not in frames_by_id or (parent is not None and parent not in seen):
            raise ValueError("invalid junction hierarchy")
        stations = frames_by_id[name]
        if len(stations)<2:
            raise ValueError("missing stations")
        seen[name] = stations
        if parent is None:
            continue
        p = _xyz(stations[0]["center"])
        candidates = []
        host = seen[parent]
        for j,(a,b) in enumerate(zip(host,host[1:])):
            origin = _xyz(a["center"])
            delta = _sub(_xyz(b["center"]),origin)
            den = _dot(delta,delta)
            if den<=0:
                raise ValueError("collapsed host interval")
            t = min(1.,max(0.,_dot(_sub(p,origin),delta)/den))
            center = [x+t*d for x,d in zip(origin,delta)]
            candidates.append((dist(center,p),j,t,center))
        offset,j,t,center = min(candidates)
        radii = [(1-t)*x+t*y for x,y in zip(host[j]["radii"],host[j+1]["radii"])]
        scale = min(*radii,*stations[0]["radii"])
        if not isfinite(scale) or scale<=0:
            raise ValueError("invalid junction scale")
        proposals.append(dict(parent=parent,child=name,segment=j,fraction=t,
                              center=center,offset=offset,radius=scale))
    return proposals


def _area(a,b,c):
    return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])


def _distance2(a,b):
    x,y = b[0]-a[0],b[1]-a[1]
    d = x*x+y*y
    f = min(1.,max(0.,-(a[0]*x+a[1]*y)/d)) if d else 0.
    return (a[0]+x*f)**2+(a[1]+y*f)**2


def _boundary(faces):
    edges = set()
    for tri in faces:
        for i,k in zip(tri,tri[1:]+tri[:1]):
            if (k,i) in edges:
                edges.remove((k,i))
            else:
                edges.add((i,k))
    nxt = dict(edges)
    if len(nxt)<3 or len(nxt)!=len(edges):
        raise ValueError("non-disk cut")
    loop = [min(nxt)]
    while loop[-1] in nxt:
        loop.append(nxt.pop(loop[-1]))
    if nxt or loop.pop()!=loop[0]:
        raise ValueError("multiple cut boundaries")
    return loop


def _triangles(idx):
    return [tuple(idx[k:k+3]) for k in range(0,len(idx),3)]


def _align(a,b,pos):
    k = min(range(len(a)),key=lambda i:dist(pos[a[i]],pos[b[0]]))
    return a[k:]+a[:k]


def _trim(faces, loops, station, start):
    # C23 cap fans have one non-ring pole each. Delete the selected cap,
    # its rounded layers and buried strips up to a single retained ring.
    layer = {i:j for j,row in enumerate(loops) for i in row}
    keep = []
    for tri in faces:
        ids = [layer[i] for i in tri if i in layer]
        if len(ids)<2:
            keep.append(tri)
            continue
        if (min(ids)>=station if start else max(ids)<=station):
            keep.append(tri)
    return keep


def _sides(face):
    a,b,c = face
    return ((a,b),(b,c),(c,a))


def _normal(pos,face):
    a,b,c = (pos[i] for i in face)
    return _cross(_sub(b,a),_sub(c,a))


def _extent(pos,face):
    return tuple((min(q),max(q)) for q in zip(*(pos[k] for k in face)))


def _overlap(a,b):
    return (a[0][0]<=b[0][1] and b[0][0]<=a[0][1] and
            a[1][0]<=b[1][1] and b[1][0]<=a[1][1] and
            a[2][0]<=b[2][1] and b[2][0]<=a[2][1])


def _orientation(pos,i,k,x,y):
    # Sort once so that swapping endpoints is an exact sign change.
    ids = i,k,x,y
    parity = sum(v>u for j,v in enumerate(ids) for u in ids[j+1:])
    a,b,c,d = [pos[z] for z in sorted(ids)]
    p,q,r = _sub(b,a),_sub(c,a),_sub(d,a)
    value = _dot(p,_cross(q,r))
    if abs(value)<=2e-14*hypot(*p)*hypot(*q)*hypot(*r):
        from fractions import Fraction
        a,b,c,d = (tuple(map(Fraction,v)) for v in (a,b,c,d))
        value = _dot(_sub(b,a),_cross(_sub(c,a),_sub(d,a)))
    return -value if parity%2 else value


def _trace(host,branch,pos,colors,color):
    """Oriented surface intersection. A crossing belongs to one source
    edge and one opposite face. Both adjacent triangles reuse that node.
    Only transverse cuts can define a new manifold seam.
    """
    from collections import defaultdict
    splits = defaultdict(list)
    cuts = defaultdict(list)
    cache = {}
    successor = {}
    bounds = _extent(pos,{k for f in branch for k in f})
    from math import ulp
    epsilon = 64*ulp(max(abs(x) for interval in bounds for x in interval))
    nearby = [(f,b) for f in host if _overlap(b:=_extent(pos,f),bounds)]
    if not nearby:
        raise ValueError("separate contact bounds")
    zone = _extent(pos,{k for f,_ in nearby for k in f})
    normals = {f:_normal(pos,f) for f,_ in nearby}
    # Long, thin sweeps span many disjoint boxes. Bisect on the
    # longest chart extent; triangle order is stable inside each leaf.
    def tree(items):
        box = tuple((min(b[d][0] for _,b in items),max(b[d][1] for _,b in items))
                    for d in range(3))
        if len(items)<=12:
            return box,items,()
        axis = max(range(3),key=lambda d:box[d][1]-box[d][0])
        items.sort(key=lambda pair:sum(pair[1][axis]))
        half = len(items)//2
        return box,(),(tree(items[:half]),tree(items[half:]))

    index = tree(nearby)

    def candidates(node,box):
        bounds,items,children = node
        if _overlap(bounds,box):
            yield from items
            for child in children:
                yield from candidates(child,box)
    nodes = {}

    def visit(i,k,face,n):
        if i>k:
            i,k = k,i
        key = (i,k,face)
        if key in cache:
            return cache[key]
        cache[key] = None
        a,b = pos[i],pos[k]
        anchor = pos[face[0]]
        s,t = _dot(n,_sub(a,anchor)),_dot(n,_sub(b,anchor))
        if (s>=0)==(t>=0):
            return None
        u = s/(s-t)
        p = [x+u*(y-x) for x,y in zip(a,b)]
        # Test signed tetrahedra on original edges, never an already
        # rounded plane hit. Reciprocal edge tests share a predicate.
        for x,y in _sides(face):
            side = _orientation(pos,i,k,x,y)
            if (t>s and side<0) or (t<s and side>0):
                return None
        # Symmetry planes can yield two edge hits differing only in
        # cancellation noise near zero. Reuse an existing point, never
        # shift a station or insert a second coincident seam.
        quantized = tuple(0. if abs(x)<=epsilon else x for x in _packed(p))
        key_id = nodes.setdefault(quantized,len(pos))
        if key_id==len(pos):
            pos.append(p)
            colors.append(list(color))
        splits[i,k].append((u,key_id))
        cache[key] = key_id
        return key_id

    for g in branch:
        box = _extent(pos,g)
        if not _overlap(box,zone):
            continue
        ng = _normal(pos,g)
        for f,other in candidates(index,box):
            if not _overlap(box,other):
                continue
            nf = normals[f]
            ends = [visit(i,k,g,ng) for i,k in _sides(f)]
            ends.extend(visit(i,k,f,nf) for i,k in _sides(g))
            hits = list(dict.fromkeys(x for x in ends if x is not None))
            if len(hits)<2:
                continue
            if len(hits)!=2:
                raise ValueError("ambiguous section crossing")
            a,b = hits
            # On the host, n_host x direction points out of the branch.
            orientation = _dot(_sub(pos[b],pos[a]),_cross(ng,nf))
            if not orientation:
                raise ValueError("tangent section crossing")
            if orientation<0:
                a,b = b,a
            if b in successor:
                raise ValueError("forked crossing")
            successor[b] = a
            cuts[f].append((a,b))
            cuts[g].append((b,a))
    if not successor:
        raise ValueError("no transverse contact")
    loops = []
    while successor:
        loop = [min(successor)]
        while loop[-1] in successor:
            loop.append(successor.pop(loop[-1]))
        if loop.pop()!=loop[0] or len(loop)<3:
            raise ValueError("open seam at previous contact")
        loops.append(loop)
    if len(nodes)!=sum(map(len,loops)):
        raise ValueError("unresolved float32 crossing")
    return loops,cuts,{k:list(dict.fromkeys(x for _,x in sorted(v))) for k,v in splits.items()}


def _ears(poly,pos,normal,source):
    """Triangulate one simple exterior polygon in its source face plane."""
    def turn(a,b,c):
        return _dot(normal,_cross(_sub(pos[b],pos[a]),_sub(pos[c],pos[a])))
    # Projected ears with divergent binary32 winding are unusable.
    # A nearly collinear run is common when a long source face receives
    # many crossings. Maximize the weakest normalized area, instead of
    # peeling slivers from the trace in insertion order.
    grid = {k:_packed(pos[k]) for k in poly}
    def quality(a,b,c):
        if turn(a,b,c)<=0:
            return 0.
        x,y,z = grid[a],grid[b],grid[c]
        v = _cross(_sub(y,x),_sub(z,x))
        if _dot(v,normal)<=0:
            return 0.
        q = hypot(*v)/(dist(x,y)**2+dist(y,z)**2+dist(z,x)**2)
        return q if any(k in source for k in (a,b,c)) else q*1e-6
    if len(poly)>96:
        # Keep memory bounded for very large holes.
        while len(poly)>96:
            candidates = []
            for i,b in enumerate(poly):
                a,c = poly[i-1],poly[(i+1)%len(poly)]
                q = quality(a,b,c)
                if q and not any(k not in (a,b,c) and min(turn(a,b,k),turn(b,c,k),turn(c,a,k))>=0
                                 for k in poly):
                    candidates.append((q,i,(a,b,c)))
            if not candidates:
                raise ValueError("unresolved contact ear")
            _,i,tri = max(candidates)
            yield tri
            poly.pop(i)
    n = len(poly)
    best = {(i,i+1):1. for i in range(n-1)}
    split = {}
    for span in range(2,n):
        for i in range(n-span):
            k = i+span
            for b in range(i+1,k):
                limit = min(best.get((i,b),0.),best.get((b,k),0.))
                if limit<=best.get((i,k),0.):
                    continue
                q = min(limit,quality(poly[i],poly[b],poly[k]))
                if q>best.get((i,k),0.):
                    best[i,k] = q
                    split[i,k] = b
    stack = [(0,n-1)]
    while stack:
        i,k = stack.pop()
        if k==i+1:
            continue
        if (i,k) not in split:
            raise ValueError("no oriented float32 triangulation")
        b = split[i,k]
        yield poly[i],poly[b],poly[k]
        stack.extend(((i,b),(b,k)))


def _exterior(faces,pos,cuts,splits):
    """Keep the left side of oriented chords. Flood only across uncut
    original edges, never through an existing interface or into a cap.
    """
    kept,untouched = [],[]
    label = {}

    def mark(i,outside):
        if label.setdefault(i,outside)!=outside:
            raise ValueError("inconsistent contact side")

    for face in faces:
        if face not in cuts:
            untouched.append(face)
            continue
        nxt = dict(cuts[face])
        ends = set(nxt.values())
        rim = []
        for a,b in _sides(face):
            rim.append(a)
            if a<b:
                rim.extend(splits.get((a,b),()))
            else:
                rim.extend(reversed(splits.get((b,a),())))
        start = next((i for i,k in enumerate(rim) if k in ends or k in nxt),None)
        if start is None:
            # A narrow opening can fit entirely inside a coarse face.
            # Triangulate the punctured face in its oriented plane. All
            # original edges survive for a possible second nearby cut.
            loop = [next(iter(nxt))]
            while loop[-1] in nxt:
                loop.append(nxt.pop(loop[-1]))
            if loop.pop()!=loop[0] or nxt:
                raise ValueError("nested contours inside one facet")
            normal = _normal(pos,face)
            drop = max(range(3),key=lambda q:abs(normal[q]))
            i,k = (drop+1)%3,(drop+2)%3
            if normal[drop]<0:
                i,k = k,i
            uv = {x:(pos[x][i],pos[x][k]) for x in rim+loop}
            center = tuple(sum(uv[x][d] for x in loop)/len(loop) for d in (0,1))
            uv = {x:_sub(y,center) for x,y in uv.items()}
            kept.extend(_annulus(rim,loop[::-1],uv))
            for a in rim:
                mark(a,True)
            continue
        rim = rim[start:]+rim[:start]
        outside = False
        for a,b in zip(rim,rim[1:]+rim[:1]):
            if a in ends:
                outside = True
            elif a in nxt:
                outside = False
            else:
                mark(a,outside)
            if outside:
                nxt[a] = b
        while nxt:
            poly = [next(iter(nxt))]
            while poly[-1] in nxt:
                poly.append(nxt.pop(poly[-1]))
            if poly.pop()!=poly[0]:
                raise ValueError("unclosed clipped face")
            kept.extend(_ears(poly,pos,_normal(pos,face),face))
    # Components without a boundary classification cannot be silently lost.
    from collections import defaultdict
    graph = defaultdict(list)
    for a,b,c in untouched:
        graph[a].extend((b,c))
        graph[b].extend((a,c))
        graph[c].extend((a,b))
    todo = list(label)
    while todo:
        a = todo.pop()
        for b in graph.get(a,()):
            if b not in label:
                todo.append(b)
            mark(b,label[a])
    for face in untouched:
        if face[0] not in label:
            raise ValueError("unclassified contact patch")
        if label[face[0]]:
            kept.append(face)
    if not kept:
        raise ValueError("buried part")
    return kept


def _partial(host,branch,pos,colors,part):
    loops,cuts,splits = _trace(host,branch,pos,colors,part["color"])
    return (_exterior(host,pos,cuts,splits),
            _exterior(branch,pos,cuts,splits),loops)



def _lateral(host,pos,colors,part,loops):
    # Work in the child's elliptic chart. Only the frontmost host sheet
    # crossing the footprint is eligible. Reject missing or folded sheets.
    from math import pi, sin, cos
    base = loops[4]
    origin = part["points"][0]
    a,b = part["radii"][0]
    u = [x/a for x in _sub(pos[base[0]],origin)]
    v = [x/b for x in _sub(pos[base[len(base)//4]],origin)]
    w = _cross(u,v)
    if abs(hypot(*w)-1)>1e-6:
        raise ValueError("non-cardinal child ring")

    def chart(p):
        r = _sub(p,origin)
        return _dot(r,u)/a,_dot(r,v)/b,_dot(r,w)

    uv = {i:chart(pos[i]) for face in host for i in face}
    cut,rest = [],[]
    margin = .12
    origin2 = (0.,0.)
    for face in host:
        x,y,z = [uv[k] for k in face]
        sides = ((x,y),(y,z),(z,x))
        inside = (_area(x,y,z)>0 and
                  (all(_area(p,q,origin2)>=0 for p,q in sides) or
                   any(_distance2(p,q)<(1+margin)**2 for p,q in sides)))
        (cut if inside else rest).append(face)
    rim = _boundary(cut)
    if any(_distance2(uv[i],uv[k])<(1+margin)**2 for i,k in zip(rim,rim[1:]+rim[:1])):
        raise ValueError("branch footprint exceeds host")

    def height(p):
        for face in cut:
            x,y,z = [uv[i] for i in face]
            den = _area(x,y,z)
            h,k,l = _area(y,z,p)/den,_area(z,x,p)/den,_area(x,y,p)/den
            if min(h,k,l)>=-1e-10:
                return h*x[2]+k*y[2]+l*z[2]
        raise ValueError("incomplete host chart")

    # Quarter round in section coordinates. Every row approaches the
    # original child ellipse from outside; its thickness is never clamped.
    rows = []
    # Resolve the extra rotation in the fillet by bisecting the
    # ellipse parameter intervals locally. Retain every original ray.
    rays = []
    for i,k in zip(base,base[1:]+base[:1]):
        x,y,_ = chart(pos[i])
        r,s,_ = chart(pos[k])
        size = hypot(x+r,y+s)
        if not size:
            raise ValueError("ambiguous section interval")
        rays.extend(((x,y),((x+r)/size,(y+s)/size)))
    for j in range(6):
        angle = j*pi/10
        factor = 1+margin*(1-sin(angle))
        row = []
        for x,y in rays:
            h = height((factor*x,factor*y))+margin*min(a,b)*(1-cos(angle))
            p = [s+factor*(a*x*dx+b*y*dy)+h*t for s,dx,dy,t in zip(origin,u,v,w)]
            uv[len(pos)] = chart(p)
            row.append(len(pos))
            pos.append(p)
            colors.append(list(part["color"]))
        rows.append(row)
    highest = max(uv[i][2] for i in rows[-1])
    station = next((j for j in range(5,len(loops)-4)
                    if min(chart(pos[i])[2] for i in loops[j])>highest),None)
    if station is None:
        raise ValueError("branch has no exposed ring")
    # Constrained strip on host. Demand positive projected areas to
    # prevent folds and forbid shortcuts across the mouth.
    rest.extend(_annulus(rim,rows[0],uv))
    return rest,rows,station


def _annulus(rim,mouth,uv):
    # Dynamic programming on cyclic order, minimizing squared edge length.
    # Disallow a full wrap of one loop while staying at a single opposite vertex.
    n,m = len(rim),len(mouth)
    # At the nearest projected rim vertex an outward radial seam to
    # the convex mouth is visible even on very elongated chart triangles.
    best = min(range(n),key=lambda j:hypot(*uv[rim[j]][:2]))
    a = rim[best:]+rim[:best]
    offset = min(range(m),key=lambda k:dist(uv[a[0]][:2],uv[mouth[k]][:2]))
    mouth = mouth[offset:]+mouth[:offset]
    cost = {(0,0):0.}
    back = {}
    for i in range(n+1):
        for j in range(m+1):
            if (i,j) not in cost:
                continue
            p,q = a[i%n],mouth[j%m]
            for di,dj,tri in ((1,0,(p,a[(i+1)%n],q)),(0,1,(p,mouth[(j+1)%m],q))):
                x,y = i+di,j+dj
                if x>n or y>m or (x,y) in ((0,m),(n,0)):
                    continue
                if _area(*(uv[k] for k in tri))<=0:
                    continue
                c = cost[i,j]+dist(uv[a[x%n]],uv[mouth[y%m]])**2
                if c<cost.get((x,y),float("inf")):
                    cost[x,y] = c
                    back[x,y] = (i,j,tri)
    if (n,m) not in back:
        raise ValueError("no monotone exterior annulus")
    out = []
    i,j = n,m
    while i or j:
        i,j,tri = back[i,j]
        out.append(tri)
    return out[::-1]


def stitch(plan, surface):
    """C23 rounded sweeps. Consume closed caps only on a successful joint."""
    parts = {p["id"]:p for p in plan["parts"]}
    loops = surface["rings"]
    pos,colors = list(surface["positions"]),list(surface["colors"])
    faces = {k:[] for k in parts}
    shared = set(surface.get("shared_ends",()))
    end_children = {}
    for key,p in parts.items():
        parent = p["parent"]
        if parent is not None:
            axis = parts[parent]["points"]
            if p["points"][0] in (axis[0],axis[-1]):
                end_children.setdefault((parent,p["points"][0]==axis[0]),[]).append(key)
    for group in end_children.values():
        if len(group)>1:
            shared.update(group)
    for owner,tri in zip(surface["face_parts"],_triangles(surface["indices"]),strict=True):
        faces[owner].append(tri)
    attachments = []
    for name,p in parts.items():
        parent = p["parent"]
        if parent is None:
            continue
        child = loops[name]
        host = loops[parent]
        axis = parts[parent]["points"]
        start = p["points"][0]
        try:
            if name in shared:
                faces[parent],faces[name],boundaries = _partial(
                    faces[parent],faces[name],pos,colors,p)
                attachments.extend(dict(child=name,parent=parent,boundary=row) for row in boundaries)
                continue
            if start==axis[0] or start==axis[-1]:
                first = start==axis[0]
                end = 4 if first else len(host)-5
                mouth = host[end][::-1] if first else host[end][:]
                faces[parent] = _trim(faces[parent],host,end,first)
                station = 5
                rows = [_align(mouth,child[station],pos)]
            else:
                first_added = len(pos)
                try:
                    rest,rows,station = _lateral(faces[parent],pos,colors,p,child)
                    # Large host faces can span two disjoint holes. A disk
                    # cut must not remove a previous opening's incident edge.
                    protected = [a["boundary"] for a in attachments
                                 if parent in (a["child"],a["parent"])]
                    if protected:
                        edges = {tuple(sorted(e)) for f in rest for e in _sides(f)}
                        if any(tuple(sorted((i,row[k-1]))) not in edges
                               for row in protected for k,i in enumerate(row)):
                            raise ValueError("competing chart cuts")
                except ValueError:
                    # No valid single-valued chart. Discard its trial samples,
                    # then work directly in 3D on the unchanged input triangles.
                    del pos[first_added:]
                    del colors[first_added:]
                    faces[parent],faces[name],boundaries = _partial(
                        faces[parent],faces[name],pos,colors,p)
                    attachments.extend(dict(child=name,parent=parent,boundary=row) for row in boundaries)
                    continue
                faces[parent] = rest
            faces[name] = _trim(faces[name],child,station,True)
            rows.append(child[station])
            for a,b in zip(rows,rows[1:]):
                _,idx = bridge(pos,a,b)
                faces[name].extend(_triangles(idx))
            attachments.append(dict(child=name,parent=parent,boundary=rows[0]))
        except ValueError as exc:
            raise ValueError(f"join {parent}/{name}: {exc}") from exc
    # Both owners must retain the interface in opposite directions.
    owners_by_edge = {}
    for owner,tris in faces.items():
        for tri in tris:
            for a,b in zip(tri,tri[1:]+tri[:1]):
                if (a,b) in owners_by_edge:
                    raise ValueError("non-manifold join")
                owners_by_edge[a,b] = owner
    if any((b,a) not in owners_by_edge for a,b in owners_by_edge):
        raise ValueError("open junction")
    for link in attachments:
        row = link["boundary"]
        for a,b in zip(row,row[1:]+row[:1]):
            if (owners_by_edge.get((a,b))!=link["child"] or
                    owners_by_edge.get((b,a))!=link["parent"]):
                raise ValueError("damaged attachment")
    idx,owners = [],[]
    for name,tris in faces.items():
        owners.extend([name]*len(tris))
        idx.extend(i for tri in tris for i in tri)
    used = sorted(set(idx))
    remap = {i:j for j,i in enumerate(used)}
    for link in attachments:
        if not all(i in remap for i in link["boundary"]):
            raise ValueError("overlapping junctions")
        link["boundary"] = [remap[i] for i in link["boundary"]]
    return dict(positions=[pos[i] for i in used],colors=[colors[i] for i in used],
                indices=[remap[i] for i in idx],face_parts=owners,
                attachments=attachments,sharp_edges=[])
