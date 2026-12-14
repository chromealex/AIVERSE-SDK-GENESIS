"""S1.1 endpoint measurements. GPU-TWIN: exempt — offline GLB audit."""
from collections import defaultdict
from math import dist, hypot, fsum
import struct
import morphospace_detail as q
from morphospace_detail import need, dot, cross, sub
from morphospace import sections


def schedule(plan):
    """Plan-only decisions keyed by (part ID, twice station index)."""
    sections.validate(plan)
    slots, links, parts = defaultdict(set), defaultdict(set), {}
    for part in plan["parts"]:
        name, parent = part["id"], part["parent"]
        need(name not in parts, "duplicate part")
        if parent is not None:
            need(parent in parts, "hierarchy")
            axis = parts[parent]["points"]
            child = name, 0
            slots[child].add(name)
            matches = [i for i in (0,len(axis)-1)
                       if tuple(part["points"][0]) == tuple(axis[i])]
            need(len(matches)<2, "double-ended match")
            for i in matches:
                host = parent, 2*i
                slots[host].add(name)
                links[host].add(child)
                links[child].add(host)
        parts[name] = part
    todo = [k for k in slots if len(slots[k])>1]
    result = {}
    while todo:
        key = todo.pop()
        if key in result:
            continue
        name,k = key
        result[key] = dict(interfaces=sorted(slots[key]), station=k/2,
                           segment=max(0,k//2-1), fraction=.75 if k else .25)
        todo.extend(sorted(links[key]))
    return result


def centroid(loops):
    weighted = [(dist(a,b),tuple((x+y)/2 for x,y in zip(a,b)))
                for loop in loops for a,b in zip(loop,loop[1:]+loop[:1])]
    total = fsum(w for w,_ in weighted)
    need(total>0, "empty interface")
    return tuple(fsum(w*p[i] for w,p in weighted)/total for i in range(3))


def _turn(a,b,c):
    return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])


def _widths(poly):
    edges = list(zip(poly,poly[1:]+poly[:1]))
    need(len(poly)>=3 and len(set(poly))==len(poly), "collapsed cut")
    for i,(a,b) in enumerate(edges):
        prev = poly[i-1]
        if _turn(prev,a,b)==0:
            need(sum((x-y)*(z-y) for x,y,z in zip(prev,a,b))<0, "backtrack")
        for c,d in edges[i+1:]:
            if b==c or d==a or any(max(x,y)<min(z,w) or max(z,w)<min(x,y)
                                   for x,y,z,w in zip(a,b,c,d)):
                continue
            need(_turn(a,b,c)*_turn(a,b,d)>0 or _turn(c,d,a)*_turn(c,d,b)>0,
                 "self-intersecting cut")
    spans = []
    for i in (0,1):
        hits = []
        for j,(a,b) in enumerate(edges):
            x,y = a[1-i],b[1-i]
            if x==0:
                need(poly[j-1][1-i]*y<0, "axis tangency")
                hits.append(a[i])
            elif x*y<0:
                hits.append(a[i]+(b[i]-a[i])*x/(x-y))
        need(len(hits)==2 and min(hits)<0<max(hits), "ambiguous axis")
        spans.append(sorted(hits))
    return spans


def _contour(tris,p,frame):
    on_plane = set()
    adj = defaultdict(list)
    for tri in tris:
        cuts = set()
        for a,b in zip(tri,tri[1:]+tri[:1]):
            a,b = sorted((a,b))
            x,y = dot(sub(a,p),frame[2]),dot(sub(b,p),frame[2])
            need(x or y, "coplanar edge")
            if x==0 or y==0:
                vertex = a if x==0 else b
                on_plane.add(vertex)
                cuts.add(vertex)
            elif x*y<0:
                cuts.add(q.add(a,sub(b,a),x/(x-y)))
        if len(cuts)==2:
            a,b = sorted(cuts)
            adj[a].append(b)
            adj[b].append(a)
    need(adj and all(len(v)==2 for v in adj.values()), "missing or open cut")
    first = here = min(adj)
    cycle = []
    while here in adj:
        cycle.append(here)
        a,b = adj.pop(here)
        here = b if len(cycle)>1 and a==cycle[-2] else a
    need(here==first and not adj, "multiple cuts")
    # Test after assembly: an incident triangle can touch a valid cycle vertex.
    need(on_plane.issubset(cycle), "isolated plane contact")
    return _widths([tuple(dot(sub(v,p),d) for d in frame[:2]) for v in cycle])


def _seam_tree(points, faces):
    """Spatial index with no knowledge of the face map."""
    boxes = []
    for face in faces:
        a, b, c = (points[i] for i in face)
        boxes.append(tuple((min(x), max(x)) for x in zip(a, b, c)))

    def build(ids):
        bounds = tuple((min(boxes[i][k][0] for i in ids),
                        max(boxes[i][k][1] for i in ids)) for k in range(3))
        if len(ids) <= 16:
            return bounds, ids, ()
        axis = max(range(3), key=lambda k: bounds[k][1]-bounds[k][0])
        ids.sort(key=lambda i: sum(boxes[i][axis]))
        mid = len(ids)//2
        return bounds, (), (build(ids[:mid]), build(ids[mid:]))

    if not faces:
        raise ValueError("empty surface")
    return build(list(range(len(faces))))


def _walls(tree, points, faces, p, direction, tol):
    """All transverse hit, including inward hits. Keep ties at seams."""
    hits = []
    todo = [tree]
    while todo:
        bounds, ids, children = todo.pop()
        lower, upper = 0., float("inf")
        for (lo, hi), x, d in zip(bounds, p, direction):
            if d == 0:
                if x < lo-tol or x > hi+tol:
                    break
            else:
                a, b = (lo-tol-x)/d, (hi+tol-x)/d
                lower, upper = max(lower, min(a,b)), min(upper, max(a,b))
                if lower > upper:
                    break
        else:
            todo.extend(children)
            for i in ids:
                a,b,c = (points[k] for k in faces[i])
                e,f = sub(b,a), sub(c,a)
                h = cross(direction,f)
                det = dot(e,h)
                if det == 0:
                    continue
                q = sub(p,a)
                u = dot(q,h)/det
                w = cross(q,e)
                v = dot(direction,w)/det
                # A floating-point allowance for edge hits only, in metres.
                area = hypot(*cross(e,f))
                if not area:
                    raise ValueError("degenerate seam triangle")
                if (u*area < -tol*hypot(*f) or v*area < -tol*hypot(*e)
                        or (1-u-v)*area < -tol*dist(b,c)):
                    continue
                t = dot(f,w)/det
                if t <= 0:
                    continue
                hits.append((t,i,det < 0,(1-u-v,u,v)))
    return sorted(hits)



def _plane(part,spec,triangles,wall,loops):
    p,target,frame = sections.sample(part,spec["segment"],spec["fraction"])
    tol = 2**-22*max(map(abs, (*p,*target)))
    spans = _contour(triangles,p,frame)
    for d,span in zip(frame,spans):
        for sign,t in zip((-1,1),span):
            hits = wall(p,tuple(x*sign for x in d),tol)
            need(hits and abs(hits[0][0]-abs(t))<=tol, "obscured cut")
            need(all(out and owner==part["id"] for r,owner,out in hits
                     if r<=hits[0][0]+tol), "ambiguous first wall")
    radii = [(b-a)/2 for a,b in spans]
    original = part["radii"][-1 if spec["station"] else 0]
    errors = [max(abs(r-v)/v for v in (x,y)) for r,x,y in zip(radii,target,original)]
    seams = [loops[key] for key in spec["interfaces"]]
    return dict(**spec, origin=p, frame=frame, spans=spans, radii=radii, errors=errors,
                target=target, endpointTarget=original, center=centroid(seams),
                seamCenters=[centroid([loop]) for loop in seams])


# Preserve ordinary station probes from Q1 a0d6bba8.
def measure(part, triangles, loops, planes):
    name = part["id"]
    points = part["points"]
    basis = sections.frames(part)
    last = 2*(len(points)-1)
    centers, records = [], []
    for k in range(last+1):
        i = min(k//2, len(points)-2)
        p, target, frame = sections.sample(part, i, k/2-i, basis)
        u,v,t = frame
        label = f"{name}@{k/2:g}"
        # Allow only float32 station-plane arithmetic at a boundary edge.
        tol = 2**-22*max(map(abs, (*p,*target)))
        axial = 0.
        if k in planes:
            record = planes[k]
            centers.append(record["center"])
            records.append(record)
            continue
        if k in loops:
            center, measured = q.interface(loops[k], p, frame, label)
        else:
            if k in (0,last):
                direction = t if k else tuple(-x for x in t)
                half = dist(points[i],points[i+1])/2
                origin = q.add(p,direction,-half)
                end = q.hit(triangles,origin,direction,tol,label+" endpoint")
                # Measure the rim at the station, not the smaller end disk.
                axial = (end-half)*(1 if k else -1)
            dx,rx = q.opposite(triangles,p,u,tol,label+" u")
            dy,ry = q.opposite(triangles,p,v,tol,label+" v")
            center = q.add(q.add(q.add(p,u,dx),v,dy),t,axial)
            measured = (rx,ry)
        centers.append(center)
        records.append(dict(station=k/2, center=center, axialOffset=axial, radii=measured,
                            errors=[abs(x-y)/y for x,y in zip(measured,target)]))
    actual, expected = q.length(centers), q.length(points)
    return dict(id=name, length=actual, lengthError=abs(actual-expected)/expected,
                sections=records, interfaces=[records[k] for k in sorted(loops.keys() | planes.keys())])


def _inspect(data, plan, audit):
    specs = schedule(plan)
    import morphospace_boundary as boundary
    physical = boundary.validate(data,plan,audit)
    points,faces,materials = q.decoded(data)
    need(materials==audit["faceMaterials"], "material permutation")
    owners = audit["faceParts"]
    parts = {p["id"]:p for p in plan["parts"]}
    by_id,loops = q.patches(points,faces,owners,audit["joins"],parts)
    need(physical["interfaces"]==loops and physical["mapSha256"]==q.digest(audit),
         "inconsistent physical seam")
    ends = defaultdict(dict)
    for child,loop in loops.items():
        parent = parts[child]["parent"]
        if (child,0) not in specs:
            need(0 not in ends[child], "unexpected root conflict")
            ends[child][0] = loop
        else:
            need(parent is not None, "unexpected root conflict")
        if parent is not None:
            axis = parts[parent]["points"]
            for i in (0,len(axis)-1):
                if tuple(parts[child]["points"][0])==tuple(axis[i]) and (parent,2*i) not in specs:
                    need(2*i not in ends[parent], "unexpected endpoint conflict")
                    ends[parent][2*i] = loop
    planes = defaultdict(dict)
    if specs:
        tree = _seam_tree(points,faces)
        def wall(p,d,tol):
            return [(t,owners[i],out) for t,i,out,_ in _walls(tree,points,faces,p,d,tol)]
        tris = defaultdict(list)
        for tri,name in zip(faces,owners):
            tris[name].append(tuple(points[i] for i in tri))
        for (name,k),spec in sorted(specs.items()):
            try:
                planes[name][k] = _plane(parts[name],spec,tris[name],wall,loops)
            except ValueError as exc:
                raise ValueError(f"{exc} {name}@{k/2:g}") from exc
    results = [measure(part,by_id[name],ends[name],planes[name]) for name,part in parts.items()]
    worst = max((p["lengthError"],p["id"]) for p in results)
    axes = [max((s["errors"][k],p["id"],s["station"])
                for p in results for s in p["sections"]) for k in (0,1)]
    return dict(version="S1.1",planes=dict(planes),parts=len(results),
                sections=sum(len(p["sections"]) for p in results),
                maxLengthError=worst[0], worstLength=worst[1], worstAxes=axes,
                maxRadiusError=max(a[0] for a in axes), measurements=results,
                mapSha256=q.digest(audit))


def inspect(data, plan, audit):
    try:
        return _inspect(data,plan,audit)
    except (KeyError,IndexError,TypeError,AttributeError,ArithmeticError,struct.error) as error:
        raise ValueError("invalid S1 input") from error


def validate(data, plan, audit):
    report = inspect(data, plan, audit)
    need(report["maxLengthError"]<=.10, "length "+report["worstLength"])
    for k,(error,name,station) in enumerate(report["worstAxes"]):
        need(error<=.15, f"radius {name}@{station:g} axis={k} error={error}")
    return report
