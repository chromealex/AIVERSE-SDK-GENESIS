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


def _rim_edges(faces):
    seen = set()
    for face in faces:
        if len(face) != 3 or len(set(face)) != 3:
            raise ValueError("invalid cut triangle")
        for a,b in _sides(face):
            if (a,b) in seen:
                raise ValueError("duplicate cut direction")
            seen.add((a,b))
    return {(a,b) for a,b in seen if (b,a) not in seen}


def boundary_loops(faces):
    """All oriented rims, including holes. Never join at a pinch."""
    edges = _rim_edges(faces)
    nxt = dict(edges)
    if not nxt or len(nxt) != len(edges) or set(nxt) != set(nxt.values()):
        raise ValueError("ambiguous cut boundary")
    loops = []
    for first in sorted(nxt):
        if first not in nxt:
            continue
        row = []
        a = first
        while a in nxt:
            row.append(a)
            a = nxt.pop(a)
        if a != first or len(row) < 3:
            raise ValueError("open cut boundary")
        loops.append(row)
    return loops


def boundary_components(faces):
    """Group oriented rims by edge-connected sheet, without changing ownership."""
    loops = boundary_loops(faces)
    # At a manifold vertex, oriented opposite edges form one path or
    # one cycle. A closed fan touching a second fan at its tip is unsafe.
    fans = {}
    neighbors = {}
    for a,b,c in faces:
        for i,k,h in ((a,b,c),(b,c,a),(c,a,b)):
            fans.setdefault(i,{})[k] = h
            neighbors.setdefault(i,set()).add(k)
            neighbors.setdefault(k,set()).add(i)
    starts = {a:row[(i+1)%len(row)] for row in loops for i,a in enumerate(row)}
    for a,fan in fans.items():
        b = starts.get(a,next(iter(fan)))
        while b in fan:
            b = fan.pop(b)
        if fan:
            raise ValueError("split vertex fan")
    component = {}
    for a in neighbors:
        if a in component:
            continue
        component[a] = a
        stack = [a]
        while stack:
            for b in neighbors[stack.pop()]:
                if b not in component:
                    component[b] = a
                    stack.append(b)
    sheets = {}
    for row in loops:
        sheets.setdefault(component[row[0]],[]).append(row)
    if len(sheets) != len(set(component.values())):
        raise ValueError("closed sheet without attachment")
    return list(sheets.values())


def group_boundaries(regions):
    """Consume only opposite host rims. Existing unrelated host cuts stay open."""
    available = _rim_edges(regions[0])
    result = []
    for fs in regions[1:]:
        loops = [row for sheet in boundary_components(fs) for row in sheet]
        for row in loops:
            for i,a in enumerate(row):
                edge = a,row[i-1]
                if edge not in available:
                    raise ValueError("unmatched group boundary")
                available.remove(edge)
        result.append(loops)
    return result


def _boundary(faces):
    loops = boundary_loops(faces)
    if len(loops) != 1:
        raise ValueError("multiple cut boundaries")
    return loops[0]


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
    segments = []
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
            segments.append((b,a,f,g))
            cuts[f].append((a,b))
            cuts[g].append((b,a))
    from .crossing_graph import trace
    loops = trace(segments,cache,nodes.values())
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


def _exterior(faces,pos,cuts,splits,aliases=None):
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
        if aliases:
            rim = [aliases.get(k,k) for k in rim]
            rim = [k for i,k in enumerate(rim) if k!=rim[i-1]]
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
            # A triple point can coincide with a trace endpoint at
            # output precision. Preserve the graph until classification.
            reduced = poly if aliases is None else [
                x for i,x in enumerate(poly) if _packed(pos[x])!=_packed(pos[poly[i-1]])]
            if len(reduced)>=3:
                kept.extend(_ears(reduced,pos,_normal(pos,face),face))
    # Components without a boundary classification cannot be silently lost.
    from collections import defaultdict
    graph = defaultdict(list)
    for a,b,c in untouched:
        graph[a].extend((b,c))
        graph[b].extend((a,c))
        graph[c].extend((a,b))
    if aliases:
        for k in aliases:
            graph.pop(k,None)
        for k,row in graph.items():
            graph[k] = [v for v in row if v not in aliases]
    todo = list(label)
    while todo:
        a = todo.pop()
        for b in graph.get(a,()):
            if b not in label:
                todo.append(b)
            mark(b,label[a])
    for face in untouched:
        key = next((k for k in face if k in label),None)
        if key is None:
            raise ValueError("unclassified contact patch")
        if label[key]:
            kept.append(tuple(aliases.get(k,k) for k in face) if aliases else face)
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


def _inside(point,faces,pos):
    """Odd ray parity, retry a different direction on an edge hit."""
    for direction in ((1.,.317,.213),(-.131,1.,.777),(.835,-.547,1.)):
        hits = 0
        for f in faces:
            n = _normal(pos,f)
            den = _dot(n,direction)
            if not den:
                continue
            t = _dot(n,_sub(pos[f[0]],point))/den
            if t<=0:
                continue
            p = [x+t*v for x,v in zip(point,direction)]
            side = [_dot(n,_cross(_sub(pos[b],pos[a]),_sub(p,pos[a]))) for a,b in _sides(f)]
            if min(side)<0:
                continue
            if min(side)==0:
                break
            hits += 1
        else:
            return hits%2==1
    raise ValueError("ambiguous inclusion")


def _arrange(parts,faces,pos,colors,require_crossing=False):
    """Intersect all candidates on the same closed surfaces before cutting."""
    from collections import defaultdict
    from itertools import combinations
    boxes = [_extent(pos,{k for f in fs for k in f}) for fs in faces]
    splits = defaultdict(list)
    traces = {}
    source = {f:i for i,fs in enumerate(faces) for f in fs}
    facets = {}
    chords = defaultdict(list)
    for i,k in combinations(range(len(parts)),2):
        if not _overlap(boxes[i],boxes[k]):
            continue
        try:
            rings,cuts,points = _trace(faces[i],faces[k],pos,colors,parts[0]["color"])
        except ValueError as exc:
            if i and str(exc) in ("no transverse contact","separate contact bounds"):
                continue
            raise
        traces[i,k] = rings
        for edge,new in points.items():
            splits[edge].extend(new)
        for f,segments in cuts.items():
            for a,b in segments:
                facets[a,b] = f
                chords[f].append((a,b,k if source[f]==i else i))
    # Three surfaces meet on a crossing of two directed chords in
    # their common source face. Insert the same node into all three
    # pair traces and record which side of the third sheet is exterior.
    events = defaultdict(list)
    for f,items in chords.items():
        i = source[f]
        for (a,b,k),(c,d,h) in combinations(items,2):
            if k==h or min(i,k,h)!=i:
                continue
            n = _normal(pos,f)
            u,v,w = _sub(pos[b],pos[a]),_sub(pos[d],pos[c]),_sub(pos[c],pos[a])
            den = _dot(n,_cross(u,v))
            if not den:
                continue
            t = _dot(n,_cross(w,v))/den
            r = _dot(n,_cross(w,u))/den
            if not (0<t<1 and 0<r<1):
                continue
            g,l = facets[b,a],facets[d,c]
            xyz = [x+t*y for x,y in zip(pos[a],u)]
            third = []
            for p,q,other in chords[g]:
                if other==h and facets[q,p]==l:
                    delta = _sub(pos[q],pos[p])
                    s = _dot(_sub(xyz,pos[p]),delta)/_dot(delta,delta)
                    if 0<s<1:
                        third.append((p,q,s))
            if len(third)!=1:
                raise ValueError("unresolved triple crossing")
            p,q,s = third[0]
            idx = len(pos)
            pos.append(xyz)
            colors.append(list(parts[0]["color"]))
            for x,y,m,other,z in ((a,b,t,h,l),(c,d,r,k,g),(p,q,s,i,f)):
                outward = _dot(_sub(pos[y],pos[x]),_normal(pos,z))>0
                events[x,y].append((m,idx,other,outward))
                events[y,x].append((1-m,idx,other,not outward))

    if require_crossing and not events:
        # Broad-phase overlap alone is not a request to change a seam.
        return None
    if any((0,k) not in traces for k in range(1,len(parts))):
        raise ValueError("missing direct support trace")
    live = defaultdict(list)
    visible = set()
    fillets = []
    for (i,k),rings in traces.items():
        for ring in rings:
            initial = {}
            for n,x in enumerate(ring):
                y = ring[n-1]
                for _,_,h,outside in sorted(events[y,x]):
                    initial[h] = outside
            for h,box in enumerate(boxes):
                if h in (i,k) or h in initial:
                    continue
                xyz = pos[ring[0]]
                if all(lo<=x<=hi for x,(lo,hi) in zip(xyz,box)):
                    initial[h] = not _inside(xyz,faces[h],pos)
            state = initial.copy()
            for n,x in enumerate(ring):
                y = ring[n-1]
                a = y
                for _,b,h,outside in sorted(events[y,x])+[(1.,x,None,True)]:
                    if all(state.values()):
                        live[facets[y,x]].append((a,b))
                        live[facets[x,y]].append((b,a))
                        visible.update((a,b))
                        if i:
                            fillets.append((a,b))
                    if h is not None:
                        if state[h]==outside:
                            raise ValueError("inconsistent triple crossing")
                        state[h] = outside
                    a = b
            if state!=initial:
                raise ValueError("open intersection cycle")
    partition = {}
    for edge,row in splits.items():
        origin = pos[edge[0]]
        partition[edge] = sorted((x for x in row if x in visible),key=lambda x:dist(pos[x],origin))
    aliases = {k:x for edge,row in partition.items() for x in row for k in edge
               if _packed(pos[k])==_packed(pos[x])}
    result = [_exterior(fs,pos,live,partition,aliases) for fs in faces]
    # Weld only identical packed seam positions, never nearby stations.
    canonical = {}
    def weld(k):
        return canonical.setdefault(_packed(pos[k]),k) if k in visible else k
    result = [[tuple(weld(k) for k in f) for f in region] for region in result]
    fillets = [(weld(a),weld(b)) for a,b in fillets if weld(a)!=weld(b)]
    return result,fillets


def _fillet(parts,regions,edges,pos,colors):
    """Replace each exposed sibling crease by a narrow host saddle.
    Subdivide both fans, leaving the two triple points and all original
    station vertices fixed. Never bridge a gap between separate solids.
    """
    from collections import Counter,defaultdict
    degree = Counter(k for e in edges for k in e)
    if any(n>2 for n in degree.values()):
        raise ValueError("non-manifold crease")
    active = set(degree)
    if not active:
        return
    new = {}
    fan = defaultdict(list)

    def setback(a,b):
        if b in degree:
            return b
        if (a,b) not in new:
            # Stay within both local incident triangles.
            new[a,b] = len(pos)
            pos.append([x+(y-x)*.2 for x,y in zip(pos[a],pos[b])])
            colors.append(list(parts[0]["color"]))
            fan[a].append(new[a,b])
        return new[a,b]

    saddle = []
    for i in range(len(regions)):
        remain = []
        for face in regions[i]:
            count = sum(x in active for x in face)
            if count==0:
                remain.append(face)
                continue
            if count==3:
                saddle.append(face)
                continue
            start = next(k for k,x in enumerate(face) if (x in active)==(count==1))
            a,b,c = face[start:]+face[:start]
            if count==1:
                u,v = setback(a,b),setback(a,c)
                tip,base = saddle,remain
            else:
                u,v = setback(b,a),setback(c,a)
                tip,base = remain,saddle
            tip.append((a,u,v))
            if u!=b:
                base.append((u,b,v))
            if v!=c:
                base.append((b,c,v))
        if not remain:
            raise ValueError("no exterior fan")
        regions[i] = remain
    regions[0].extend(saddle)
    # Bound displacement by the available altitude on both sides.
    # A long edge is not a valid proxy for clearance on a sliver.
    clearance = {}
    for tri in saddle:
        for i,a in enumerate(tri):
            if a in active:
                b,c = pos[tri[i-1]],pos[tri[i-2]]
                span = dist(b,c)
                if not span:
                    raise ValueError("collapsed saddle")
                altitude = hypot(*_normal(pos,tri))/span
                clearance[a] = min(clearance.get(a,altitude),altitude)
    for a,row in fan.items():
        if degree[a]!=2:
            continue
        avg = [sum(x)/len(row) for x in zip(*(pos[k] for k in row))]
        travel = dist(pos[a],avg)
        if travel:
            mix = min(.5,clearance[a]/(4*travel))
            pos[a] = [x+(y-x)*mix for x,y in zip(pos[a],avg)]


def _joint(parts,faces,pos,colors,require_crossing=False):
    first = len(pos)
    result = _arrange(parts,faces,pos,colors,require_crossing)
    if result is None:
        del pos[first:]
        del colors[first:]
        return None
    regions,edges = result
    start = len(pos)
    _fillet(parts,regions,edges,pos,colors)
    # A setback on a hairline may round exactly to its endpoint.
    # Contract only that incident zero edge, subject to a link check.
    short = {(max(a,b),min(a,b)) for fs in regions for tri in fs for a,b in _sides(tri)
             if max(a,b)>=start and _packed(pos[a])==_packed(pos[b])}
    for a,b in sorted(short,reverse=True):
        _contract(regions,a,b)
    return regions,group_boundaries(regions)


def _contract(regions,a,b):
    if not any(a in f for fs in regions for f in fs):
        return
    incident = [f for fs in regions for f in fs if a in f or b in f]
    shared = [f for f in incident if a in f and b in f]
    sides = {k for f in shared for k in f}
    if (len(shared)!=2 or len(sides)!=4 or sides!=
            {k for f in incident if a in f for k in f} &
            {k for f in incident if b in f for k in f}):
        raise ValueError("non-manifold float32 contraction")
    for fs in regions:
        fs[:] = [tuple(b if k==a else k for k in f) for f in fs if f not in shared]


def _siblings(parts,children):
    requested = list(children)
    selected = set(requested)
    if len(selected)<2 or len(selected)!=len(requested) or not selected<=parts.keys():
        raise ValueError("invalid contact group")
    parents = {parts[k]["parent"] for k in selected}
    if len(parents)!=1 or None in parents:
        raise ValueError("not siblings")
    return [parents.pop()]+[k for k in parts if k in selected]


def _group_patch(parts,keys,faces,pos,colors,require_crossing=False,*,contact_guard=None):
    owners = [parts[k] for k in keys]
    sheets = [faces[k] for k in keys]
    if contact_guard is not None:
        # Exact pre-cut diagnostic for C12. A broad-phase candidate can
        # fail this stricter test even before a joint has been requested.
        contact_guard(owners,sheets,pos)
    result = _joint(owners,sheets,pos,colors,require_crossing)
    if result is None:
        return {},[]
    regions,loops = result
    links = [dict(parent=keys[0],child=k,boundary=row) for k,rims in zip(keys[1:],loops,strict=True)
             for row in rims]
    return dict(zip(keys,regions)),links


def _active(plan,surface):
    parts = {}
    for part in plan["parts"]:
        name = part["id"]
        if (not isinstance(name,str) or name in parts or
                part["parent"] is not None and part["parent"] not in parts):
            raise ValueError("invalid active hierarchy")
        parts[name] = part
    if (not parts or set(parts)!=set(surface["rings"]) or
            set(parts)!=set(surface["face_parts"]) or
            len(surface["indices"])!=3*len(surface["face_parts"]) or
            len(surface["positions"])!=len(surface["colors"]) or
            not set(surface.get("shared_ends",()))<=parts.keys()):
        raise ValueError("stale active sweeps")
    return parts


def stitch_group(plan,surface,children,*,contact_guard=None):
    """Diagnostic patch, built from original sweeps only. Inputs remain owned by C23."""
    parts = _active(plan,surface)
    keys = _siblings(parts,children)
    faces = {k:[] for k in keys}
    for owner,tri in zip(surface["face_parts"],_triangles(surface["indices"]),strict=True):
        if owner in faces:
            faces[owner].append(tri)
    pos,colors = list(surface["positions"]),list(surface["colors"])
    from . import branch_contacts, contact_regions

    def certify(owners,sheets,xyz):
        proof = contact_regions.classify(owners,sheets,xyz)
        for child in owners[1:]:
            proof.require_direct(owners[0]["id"],child["id"])
        if contact_guard is not None:
            contact_guard(owners,sheets,xyz)
    regions,links = branch_contacts.apply(parts,faces,pos,colors,keys[1:],contact_guard=certify)
    return _pack(regions,links,pos,colors)


def stitch(plan, surface, *, contact_guard=None):
    """C23 rounded sweeps. Consume closed caps only on a successful joint."""
    parts = _active(plan,surface)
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
    grouped,scheduled = set(),set()
    batches = []
    for children in surface.get("contact_groups",()):
        keys = _siblings(parts,children)
        if scheduled.intersection(keys[1:]):
            raise ValueError("duplicate contact group")
        scheduled.update(keys[1:])
        batches.append(keys)
    for keys in batches:
        regions,links = _group_patch(parts,keys,faces,pos,colors,True,contact_guard=contact_guard)
        if not links:
            continue
        from . import branch_contacts
        branch_contacts._check_rims({k:faces[k] for k in keys},regions,links)
        faces.update(regions)
        attachments.extend(links)
        grouped.update(keys[1:])
    for name,p in parts.items():
        if name in grouped:
            continue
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
    assembled,links = assemble_exterior(parts,faces,pos,colors)
    if len(links)!=len(attachments) or any(assembled[k] is not faces[k] for k in parts):
        attachments = links
    return _pack(assembled,attachments,pos,colors)


def face_components(triangles):
    """Shared-edge patches, with the same incidence test as assembly."""
    from .source_components import face_components as components
    return components(triangles)


def _interfaces(parts,components):
    rims = {}
    for owner,sheets in components.items():
        for sheet in sheets:
            for e in sheet.boundary:
                if e.other is None:
                    raise ValueError("open exterior")
                if parts[owner]["parent"] == e.other:
                    child = owner
                elif parts[e.other]["parent"] == owner:
                    continue
                elif parts[owner]["parent"] is parts[e.other]["parent"] is None:
                    if owner < e.other:
                        continue
                    child = owner
                else:
                    raise ValueError("unrelated source boundary")
                nxt = rims.setdefault((child,e.other),{})
                if e.a in nxt:
                    raise ValueError("forked attachment")
                nxt[e.a] = e.b
    result = []
    for (child,parent),nxt in rims.items():
        if set(nxt) != set(nxt.values()):
            raise ValueError("open attachment")
        while nxt:
            start = a = min(nxt)
            loop = []
            while a in nxt:
                loop.append(a)
                a = nxt.pop(a)
            if a != start or len(loop)<3:
                raise ValueError("invalid exterior loop")
            result.append(dict(child=child,parent=parent,boundary=loop))
    if any((k,p["parent"]) not in rims for k,p in parts.items() if p["parent"] is not None):
        raise ValueError("missing exterior join")
    return result


def _route(key,components,faces,pos):
    """Shortest dual path on a single neighbour between two real contact rims."""
    from heapq import heappop, heappush
    from collections import defaultdict
    by_support = defaultdict(list)
    for i,comp in enumerate(components[key]):
        for edge in comp.boundary:
            if edge.other is not None:
                by_support[edge.other].append((i,edge))
    best = None
    for other,entries in by_support.items():
        if len({i for i,e in entries})<2:
            continue
        donor = faces[other]
        incidence = {side:i for i,f in enumerate(donor) for side in _sides(f)}
        centres = [tuple(sum(x)/3 for x in zip(*(pos[k] for k in f))) for f in donor]
        # Multi-source Voronoi on the dual. A contact front reaching
        # another component defines a real sheet corridor, never a chord.
        heap,seen = [],{}
        for i,e in entries:
            centre = tuple((x+y)/2 for x,y in zip(pos[e.a],pos[e.b]))
            heappush(heap,(dist(centre,centres[e.opposite]),e.opposite,i,e,-1))
        while heap:
            length,f,i,e,prev = heappop(heap)
            if best is not None and length>best[0]:
                break
            if f in seen:
                cost,side,end,_ = seen[f]
                if side==i or best is not None and cost+length>=best[0]:
                    continue
                def walk(k):
                    path = []
                    while k!=-1:
                        path.append(k)
                        k = seen[k][3]
                    return path
                path = walk(prev)[::-1]+walk(f)
                best = (cost+length,other,path,e,end)
                continue
            seen[f] = length,i,e,prev
            for a,b in _sides(donor[f]):
                g = incidence.get((b,a))
                if g is not None and g not in seen:
                    heappush(heap,(length+dist(centres[f],centres[g]),g,i,e,f))
    return best


def _collar(parts,faces,pos,colors,key,route):
    """Cut a finite-width intrinsic saddle on existing exterior triangles.

    Both sides keep real area in every traversed triangle. New vertex
    positions and attributes use the same affine interpolation. No triangle
    spans a void, even when the underlying support is nonconvex.
    """
    from math import pi
    _,other,path,left,right = route
    donor = faces[other]
    sides = [(left.b,left.a)]
    for i,k in zip(path,path[1:]):
        edge, = [(a,b) for a,b in _sides(donor[i]) if a in donor[k] and b in donor[k]]
        sides.append(edge)
    sides.append((right.b,right.a))
    # Limit the collar to the contact neighbourhood. Do not follow a
    # distant sheet around a whole body just because the dual is connected.
    def radius(owner,x):
        p = parts[owner]
        return max(p["radii"][min(range(len(p["points"])),
                   key=lambda i:dist(x,p["points"][i]))])
    centres = [tuple((x+y)/2 for x,y in zip(pos[a],pos[b])) for a,b in sides]
    limit = max(radius(key,x)+radius(other,x) for x in (centres[0],centres[-1]))
    if sum(map(dist,centres,centres[1:])) > pi*limit:
        raise ValueError("nonlocal exterior collar")
    samples = {}
    for a,b in sides:
        for i,k in ((a,b),(b,a)):
            samples[i,k] = len(pos)
            for data in (pos,colors):
                data.append([(2*x+y)/3 for x,y in zip(data[i],data[k])])
    keep,strip = [],[]
    def emit(target,tri,original):
        normal = _normal(pos,original)
        xyz = [_packed(pos[x]) for x in tri]
        if _dot(normal,_normal(xyz,(0,1,2)))<=0:
            raise ValueError("unrepresentable exterior collar")
        target.append(tri)
    for i,k in enumerate(path):
        original = donor[k]
        tip, = set(sides[i]).intersection(sides[i+1])
        b = original.index(tip)
        a,c = original[b-1],original[(b+1)%3]
        u,v,w,x = samples[a,tip],samples[tip,a],samples[tip,c],samples[c,tip]
        for tri in ((a,u,x),(a,x,c),(v,tip,w)):
            emit(keep,tri,original)
        for tri in ((u,v,w),(u,w,x)):
            emit(strip,tri,original)
    for e in (left,right):
        f = faces[key][e.face]
        c = f[f.index(e.a)-1]
        a,b = e.a,e.b
        u,v = samples[a,b],samples[b,a]
        for tri in ((a,u,c),(u,v,c),(v,b,c)):
            emit(strip,tri,f)
    removed = set(path)
    faces[other] = [f for i,f in enumerate(donor) if i not in removed]+keep
    faces[key] = [f for i,f in enumerate(faces[key]) if i not in (left.face,right.face)]+strip



def assemble_exterior(parts,faces,pos,colors):
    """Reconstruct attachment cycles only from paired exterior half-edges."""
    from .source_components import partition, require_single
    if faces.keys() != parts.keys():
        raise ValueError("source roster mismatch")
    from . import root_contacts
    faces = root_contacts.join(parts,faces,pos,colors)
    components = partition(faces)
    faces = faces.copy()
    while any(len(cs)>1 for cs in components.values()):
        count = sum(map(len,components.values()))
        for key in parts:
            if len(components[key])>1:
                route = _route(key,components,faces,pos)
                if route is not None:
                    _collar(parts,faces,pos,colors,key,route)
                    break
        else:
            raise ValueError("no shared contact sheet")
        components = partition(faces)
        if sum(map(len,components.values())) != count-1:
            raise ValueError("invalid collar topology")
    require_single(components)
    return faces,_interfaces(parts,components)



def _pack(faces,attachments,pos,colors):
    if any(not region for region in faces.values()):
        raise ValueError("missing exterior")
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
    seams = {(a,b) for (a,b),owner in owners_by_edge.items()
             if owner != owners_by_edge[b,a]}
    for link in attachments:
        row = link["boundary"]
        if len(set(row)) != len(row) or len(row) < 3:
            raise ValueError("invalid attachment contour")
        for a,b in zip(row,row[1:]+row[:1]):
            if ((a,b) not in seams or owners_by_edge.get((a,b))!=link["child"] or
                    owners_by_edge.get((b,a))!=link["parent"]):
                raise ValueError("damaged attachment")
            seams.remove((a,b))
            seams.remove((b,a))
    if seams:
        raise ValueError("unclaimed contact edge")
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
