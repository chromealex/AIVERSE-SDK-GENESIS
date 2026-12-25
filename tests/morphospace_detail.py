"""Q1 decoded part audit. GPU-TWIN: exempt — offline test on immutable bytes."""
from collections import defaultdict
from hashlib import sha256
import json
from math import dist, hypot, isfinite
import struct
import morphospace_geometry as geometry

sub, cross, dot = geometry.sub, geometry.cross, geometry.dot


def need(test, reason):
    if not test:
        raise ValueError(reason)


def digest(value):
    return sha256(json.dumps(value, sort_keys=True, separators=(",", ":"),
                             allow_nan=False).encode()).hexdigest()


def bind(data, plan, surface, pbr=None):
    """C17 is authoritative. Convenience binding for C23 and test fixtures."""
    names = surface.get("faceParts", surface.get("face_parts"))
    groups = (pbr or surface).get("faceMaterials", [0]*len(names))
    need(len(names) == len(groups), "material map size")
    order = sorted(range(len(names)), key=groups.__getitem__)
    joins = surface.get("joins")
    if joins is None:
        joins = [dict(child=j["child"], parent=j["parent"], loop=j["boundary"])
                 for j in surface["attachments"]]
    return dict(schema="ms10q/1", sha256=sha256(data).hexdigest(),
                planSha256=digest(plan), faceParts=[names[i] for i in order],
                joins=joins, sharpEdges=surface.get("sharpEdges", []),
                faceMaterials=[groups[i] for i in order])


def decoded(data):
    doc, read = geometry.decode(data)
    world, _ = geometry.bindings(doc, read)
    points, faces, materials, offsets = [], [], [], {}
    for i, node in enumerate(doc["nodes"]):
        if "mesh" not in node:
            continue
        need(world[i] == (0, 0, 0), "transformed surface")
        for prim in doc["meshes"][node["mesh"]]["primitives"]:
            need(prim.get("mode", 4) == 4 and "targets" not in prim, "primitive")
            key = prim["attributes"]["POSITION"]
            xyz = read(key, "VEC3")
            if key not in offsets:
                offsets[key] = len(points)
                points.extend(map(tuple, xyz))
            idx = read(prim["indices"], "SCALAR", (5121, 5123, 5125))
            need(len(idx) % 3 == 0 and all(0 <= j < len(xyz) for j, in idx), "index")
            faces.extend(tuple(offsets[key]+j for j, in idx[k:k+3])
                         for k in range(0, len(idx), 3))
            materials.extend([prim.get("material", 0)]*(len(idx)//3))
    need(all(isfinite(x) for p in points for x in p), "position")
    return points, faces, materials


def edge(a, b):
    return (a, b) if a < b else (b, a)


def patches(points, faces, owners, joins, parts):
    need(len(faces) == len(owners), "face count")
    for name in parts.keys()-set(owners):
        raise ValueError("missing part "+name)
    need(set(owners) == parts.keys(), "unknown part")
    table = {}
    weld = [table.setdefault(p, i) for i, p in enumerate(points)]
    # Union edge-adjacent triangles only, never vertex neighbours.
    roots = list(range(len(faces)))

    def find(i):
        while i != roots[i]:
            roots[i] = roots[roots[i]]
            i = roots[i]
        return i

    opened, closed, borders = {}, set(), {}
    patches = defaultdict(list)
    volume = 0.
    for i, (face, name) in enumerate(zip(faces, owners)):
        a, b, c = (weld[j] for j in face)
        o = points[a]
        u, v = sub(points[b], o), sub(points[c], o)
        n = cross(u, v)
        need(hypot(*n) > 0, "zero area "+name)
        volume += dot(sub(o, points[0]), n)
        patches[name].append((o, u, v, n))
        for x, y in ((a,b), (b,c), (c,a)):
            e = edge(x,y)
            need(e not in closed, "nonmanifold edge")
            if e not in opened:
                opened[e] = (i,x)
                continue
            j, old = opened.pop(e)
            need(old == y, "edge orientation")
            closed.add(e)
            if owners[j] == name:
                roots[find(i)] = find(j)
            else:
                borders[e] = edge(name, owners[j])
    need(not opened and volume > 0, "open or inverted exterior")
    labels = {}
    for i, name in enumerate(owners):
        need(labels.setdefault(name, find(i)) == find(i), "split part "+name)
    links = defaultdict(set)
    interfaces = {}
    for join in joins:
        a, b, loop = join["child"], join["parent"], join["loop"]
        need(a in parts and b in parts and a != b and a not in interfaces,
             "join identity")
        need(parts[a]["parent"] == b or
             parts[a]["parent"] is None and parts[b]["parent"] is None, "join parent")
        need(all(type(k) is int and 0 <= k < len(points) for k in loop), "join index")
        ids = [weld[k] for k in loop]
        need(len(ids) >= 3 and len(set(ids)) == len(ids), "join loop")
        for p,q in zip(ids, ids[1:]+ids[:1]):
            need(borders.pop(edge(p,q), None) == edge(a,b), "false boundary "+a)
        links[a].add(b)
        links[b].add(a)
        interfaces[a] = [points[k] for k in ids]
    need(not borders, "unmapped interface")
    todo, seen = [next(iter(parts))], set()
    while todo:
        key = todo.pop()
        seen.add(key)
        todo.extend(links[key]-seen)
    need(len(seen) == len(parts), "detached part")
    return patches, interfaces


def add(p, d, k):
    return tuple(x+k*y for x,y in zip(p,d))


def hit(triangles, center, direction, tol, label):
    """Closest outward crossing, signed along a unit direction."""
    result = None
    for o,u,v,n in triangles:
        den = dot(n,direction)
        if den <= 0:
            continue
        delta = sub(center,o)
        t = -dot(delta,n)/den
        if t < -tol or result is not None and t >= result:
            continue
        q = add(delta,direction,t)
        # Barycentric coordinates in the actual triangle plane.
        area = dot(n,n)
        a,b = dot(cross(q,v),n), dot(cross(u,q),n)
        slack = tol*hypot(*n)*max(hypot(*u),hypot(*v))
        if a >= -slack and b >= -slack and a+b <= area+slack:
            result = t
    need(result is not None, "missing section "+label)
    return result


def opposite(triangles, c, u, tol, label):
    pos = hit(triangles,c,u,tol,label)
    neg = hit(triangles,c,tuple(-x for x in u),tol,label)
    need(min(pos,neg) > 0, "ambiguous section "+label)
    return (pos-neg)/2, (pos+neg)/2


def interface(loop, p, frame, label):
    # Intersect the actual join polygon with both axial planes.
    u,v,t = frame
    axes, axial = [], []
    for axis,perp in ((u,v),(v,u)):
        cuts = []
        for a,b in zip(loop,loop[1:]+loop[:1]):
            da,db = dot(sub(a,p),perp),dot(sub(b,p),perp)
            if (da <= 0 < db) or (db <= 0 < da):
                point = add(a,sub(b,a),da/(da-db))
                cuts.append(dot(sub(point,p),axis))
                axial.append(dot(sub(point,p),t))
        need(len(cuts)==2 and min(cuts)<0<max(cuts), "ambiguous join "+label)
        axes.append((sum(cuts)/2, abs(cuts[1]-cuts[0])/2))
    center = add(add(add(p,t,sum(axial)/4),u,axes[0][0]),v,axes[1][0])
    return center, (axes[0][1],axes[1][1])


def length(points):
    return sum(map(dist, points, points[1:]))


def measure(part, triangles, loops, sections):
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
        if k in loops:
            center, measured = interface(loops[k], p, frame, label)
        else:
            if k in (0,last):
                direction = t if k else tuple(-x for x in t)
                half = dist(points[i],points[i+1])/2
                origin = add(p,direction,-half)
                end = hit(triangles,origin,direction,tol,label+" endpoint")
                # Measure the rim at the station, not the smaller end disk.
                axial = (end-half)*(1 if k else -1)
            dx,rx = opposite(triangles,p,u,tol,label+" u")
            dy,ry = opposite(triangles,p,v,tol,label+" v")
            center = add(add(add(p,u,dx),v,dy),t,axial)
            measured = (rx,ry)
        centers.append(center)
        records.append(dict(station=k/2, center=center, axialOffset=axial, radii=measured,
                            errors=[abs(x-y)/y for x,y in zip(measured,target)]))
    actual, expected = length(centers), length(points)
    return dict(id=name, length=actual, lengthError=abs(actual-expected)/expected,
                sections=records, interfaces=[records[k] for k in sorted(loops)])


def inspect(data, plan, audit):
    from morphospace import sections
    need(audit["schema"]=="ms10q/1" and audit["sha256"]==sha256(data).hexdigest(),
         "GLB digest")
    need(audit["planSha256"]==digest(plan), "plan digest")
    sections.validate(plan)
    parts = {}
    for part in plan["parts"]:
        need(part["parent"] is None or part["parent"] in parts, "invalid parent")
        parts[part["id"]] = part
    points, faces, materials = decoded(data)
    need(materials == audit["faceMaterials"], "material permutation")
    by_id, interfaces = patches(points, faces, audit["faceParts"], audit["joins"], parts)
    ends = defaultdict(dict)
    for child,loop in interfaces.items():
        ends[child][0] = loop
    for child,loop in interfaces.items():
        parent = parts[child]["parent"]
        if parent is None:
            continue
        axis = parts[parent]["points"]
        start = parts[child]["points"][0]
        if start == axis[0] or start == axis[-1]:
            k = 0 if start == axis[0] else 2*(len(axis)-1)
            need(k not in ends[parent], "ambiguous endpoint "+parent)
            ends[parent][k] = loop
    results = []
    for name,part in parts.items():
        need(part["parent"] is None or name in interfaces, "missing join "+name)
        results.append(measure(part, by_id[name], ends[name], sections))
    worst = max((p["lengthError"],p["id"]) for p in results)
    axes = [max((s["errors"][k],p["id"],s["station"])
                for p in results for s in p["sections"]) for k in (0,1)]
    return dict(parts=len(results), sections=sum(len(p["sections"]) for p in results),
                maxLengthError=worst[0], worstLength=worst[1], worstAxes=axes,
                maxRadiusError=max(a[0] for a in axes), measurements=results,
                mapSha256=digest(audit))


def validate(data, plan, audit):
    try:
        report = inspect(data, plan, audit)
        need(report["maxLengthError"] <= .10,
             f'length {report["worstLength"]} error={report["maxLengthError"]}')
        for k,(error,name,station) in enumerate(report["worstAxes"]):
            need(error <= .15, f"radius {name}@{station:g} axis={k} error={error}")
        return report
    except (KeyError,IndexError,TypeError,AttributeError,ArithmeticError,struct.error) as error:
        raise ValueError("invalid detail input") from error
