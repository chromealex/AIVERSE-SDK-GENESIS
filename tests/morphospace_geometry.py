"""Offline Morphospace stage 1 audit of the actual GLB bytes (Python 3.10+)."""
import argparse
import hashlib
import importlib.util
from functools import lru_cache
import json
import math
from pathlib import Path
import struct
import sys


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sub(a, b):
    return a[0]-b[0], a[1]-b[1], a[2]-b[2]


def dot(a, b):
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]


def cross(a, b):
    return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2],
            a[0]*b[1] - a[1]*b[0])


def integer_grid(points):
    # A common power-of-two denominator preserves every decoded binary32 bit.
    scale = max(x.as_integer_ratio()[1] for p in points for x in p)
    return [tuple(int(x * scale) for x in p) for p in points]


def coplanar(a, b, normal, shared):
    """Project to a nonsingular plane and use closed separating axes."""
    k = max(range(3), key=lambda i: abs(normal[i]))
    u, v = (k+1)%3, (k+2)%3

    def turn(p, q, r):
        return (q[u]-p[u])*(r[v]-p[v]) - (q[v]-p[v])*(r[u]-p[u])

    def separated(poly, other):
        for i in range(len(poly)):
            p, q = poly[i-1], poly[i]
            lo = hi = 0
            if len(poly) == 3:
                d = turn(p, q, poly[i-2])
                lo, hi = min(0,d), max(0,d)
            ds = [turn(p,q,x) for x in other]
            if min(ds) > hi or max(ds) < lo:
                return True
        return False

    def touches(x, y):
        return not (separated(x,y) or separated(y,x))

    if not shared:
        return touches(a,b)
    # From a common point, any other contact ray must reach the opposite
    # edge of at least one of the two triangles before leaving their overlap.
    return (touches([p for p in a if p != shared[0]], b) or
            touches([p for p in b if p != shared[0]], a))


def interval(points, distances, axis):
    # Intersect a triangle with the other plane. Rational endpoints, d > 0.
    cuts = [(p[axis], 1) for p, d in zip(points, distances) if not d]
    for i, d in enumerate(distances):
        e = distances[i-1]
        if (d < 0 < e) or (e < 0 < d):
            cuts.append((points[i][axis]*abs(e) + points[i-1][axis]*abs(d),
                         abs(e)+abs(d)))
    x, y = cuts[0], cuts[-1]
    return (y, x) if less(y, x) else (x, y)


def less(x, y):
    return x[0]*y[1] < y[0]*x[1]


def forbidden(a, b, na, nb, shared):
    """Exactly test for any contact beyond the common indexed simplex."""
    if len(shared) == 3:
        return True
    if len(shared) == 2:
        # Noncoplanar faces sharing an edge cannot cross away from it.
        # Coplanar faces with consistent winding must have parallel normals.
        return cross(na,nb) == (0,0,0) and dot(na,nb) < 0

    db = tuple(dot(na, sub(p,a[0])) for p in b)
    if not any(db):
        return coplanar(a,b,na,shared)
    if min(db)>0 or max(db)<0 or (shared and db.count(0)==1 and min(db)*max(db)==0):
        return False
    da = tuple(dot(nb, sub(p,b[0])) for p in a)
    if min(da)>0 or max(da)<0 or (shared and da.count(0)==1 and min(da)*max(da)==0):
        return False
    line = cross(na,nb)
    axis = max(range(3), key=lambda i: abs(line[i]))
    x, y = interval(a, da, axis)
    z, w = interval(b, db, axis)
    if shared:
        # Both intervals contain the shared point. Only positive length is bad.
        return less(x,y) and less(z,w) and less(x,w) and less(z,y)
    return not (less(y,z) or less(w,x))


def overlapping(bounds):
    """BVH with inclusive boxes. Enumerate each candidate pair once."""
    def tree(ids):
        boxes = [bounds[i] for i in ids]
        box = tuple((min(a), max(b)) for a,b in
                    (zip(*column) for column in zip(*boxes)))
        if len(ids) <= 6:
            return box, ids, None
        k = max(range(3), key=lambda i: box[i][1]-box[i][0])
        ids.sort(key=lambda i: sum(bounds[i][k]))
        m = len(ids)//2
        return box, tree(ids[:m]), tree(ids[m:])

    def hit(a,b):
        return (a[0][0]<=b[0][1] and b[0][0]<=a[0][1] and
                a[1][0]<=b[1][1] and b[1][0]<=a[1][1] and
                a[2][0]<=b[2][1] and b[2][0]<=a[2][1])

    def visit(a,b):
        if not hit(a[0],b[0]):
            return
        if a is b and a[2]:
            yield from visit(a[1],a[1])
            yield from visit(a[1],a[2])
            yield from visit(a[2],a[2])
        elif a[2]:
            yield from visit(a[1],b)
            yield from visit(a[2],b)
        elif b[2]:
            yield from visit(a,b[1])
            yield from visit(a,b[2])
        else:
            for i in a[1]:
                for j in b[1]:
                    if (a is not b or i<j) and hit(bounds[i],bounds[j]):
                        yield i,j

    root = tree(list(range(len(bounds))))
    yield from visit(root,root)


# GPU-TWIN: exempt — offline test oracle, no simulation or runtime mesh changes.
def surface(points, normals, faces, labels, *, corner_ids=None):
    require(faces, "empty surface")
    grid = integer_grid(points)
    planes, triangles, boxes = [], [], []
    edges, links = {}, [{} for _ in grid]
    accumulated = [[0,0,0] for _ in grid]
    for f, ids in enumerate(faces):
        a,b,c = tri = tuple(grid[i] for i in ids)
        n = cross(sub(b,a),sub(c,a))
        require(any(n), f"degenerate {labels[f]}")
        triangles.append(tri)
        planes.append(n)
        boxes.append(tuple((min(xs),max(xs)) for xs in zip(*tri)))
        corners = ids if corner_ids is None else corner_ids[f]
        require(sum(dot(n,normals[i]) for i in corners)>0, f"winding/normal {labels[f]}")
        for j,i in enumerate(ids):
            p,q = ids[j-1],ids[j-2]
            require((i,q) not in edges, f"directed edge repeated {labels[f]}")
            edges[i,q] = f
            links[i][p] = q
            for k in range(3):
                accumulated[i][k] += n[k]

    neighbors = [[] for _ in faces]
    for (a,b),i in edges.items():
        require((b,a) in edges, f"open edge {labels[i]}")
        neighbors[i].append(edges[b,a])
    for i,ring in enumerate(links):
        require(ring, f"unused vertex {i}")
        start = cur = next(iter(ring))
        while cur in ring:
            cur = ring.pop(cur)
        require(cur==start and not ring, f"disconnected vertex fan {i}")

    # Keep one physical fan per exact position, but check every original normal.
    for f,ids in enumerate(faces):
        corners = ids if corner_ids is None else corner_ids[f]
        for i,k in zip(ids,corners):
            require(dot(accumulated[i], normals[k])>0, f"vertex normal {k}")
    del accumulated
    for i,j in overlapping(boxes):
        common = [grid[x] for x in faces[i] if x in faces[j]]
        if forbidden(triangles[i],triangles[j],planes[i],planes[j],common):
            raise ValueError(f"intersection {labels[i]} vs {labels[j]}, shared={len(common)}")

    unseen = set(range(len(faces)))
    components = 0
    while unseen:
        stack = [unseen.pop()]
        volume = 0
        while stack:
            i = stack.pop()
            volume += dot(triangles[i][0],planes[i])
            for j in neighbors[i]:
                if j in unseen:
                    unseen.remove(j)
                    stack.append(j)
        require(volume>0, "inward or flat shell")
        components += 1
    return components

def at(seq, index):
    require(type(index) is int and 0 <= index < len(seq), "index outside table")
    return seq[index]


def natural(x):
    require(type(x) is int and x >= 0, "negative or noninteger offset")
    return x


def unique(items):
    result = dict(items)
    require(len(items)==len(result), "duplicate JSON key")
    return result


def decode(data):
    require(isinstance(data,bytes) and len(data)>=28, "GLB bytes required")
    require(struct.unpack_from("<4sII",data)==(b"glTF",2,len(data)), "GLB header")
    size, tag = struct.unpack_from("<I4s",data,12)
    require(tag==b"JSON" and size%4==0 and 28+size<=len(data), "JSON chunk")
    doc = json.loads(data[20:20+size].decode("utf8"), object_pairs_hook=unique)
    length, tag = struct.unpack_from("<I4s",data,20+size)
    require(tag==b"BIN\0" and length%4==0 and 28+size+length==len(data), "BIN chunk")
    require(doc["asset"]["version"]=="2.0" and len(doc["buffers"])==1, "GLB version or buffers")
    buf = doc["buffers"][0]
    limit = natural(buf["byteLength"])
    require("uri" not in buf and 0<=length-limit<=3, "buffer length")
    binary = memoryview(data)[28+size:]
    cache = {}

    def read(index, kind=None, components=(5126,)):
        acc = at(doc["accessors"],index)
        ct = acc["componentType"]
        require(type(ct) is int and ct in components and (kind is None or acc["type"]==kind),
                "attribute type")
        require("sparse" not in acc and not acc.get("normalized"), "unsupported accessor packing")
        if index in cache:
            return cache[index]
        width = {"SCALAR":1,"VEC2":2,"VEC3":3,"VEC4":4,"MAT4":16}[acc["type"]]
        fmt = struct.Struct("<"+str(width)+{5121:"B",5123:"H",5125:"I",5126:"f"}[ct])
        view = at(doc["bufferViews"],acc["bufferView"])
        n = natural(acc["count"])
        stride = natural(view.get("byteStride",fmt.size))
        begin = natural(view.get("byteOffset",0))
        start = begin+natural(acc.get("byteOffset",0))
        end = begin+natural(view["byteLength"])
        require(n>0 and natural(view["buffer"])==0 and stride>=fmt.size and
                start+(n-1)*stride+fmt.size<=end<=limit and start%(fmt.size//width)==0,
                "accessor extent")
        if "byteStride" in view:
            require(stride%4==0 and stride<=252, "accessor stride")
        rows = [fmt.unpack_from(binary,start+i*stride) for i in range(n)]
        require(all(math.isfinite(x) for r in rows for x in r), "nonfinite attribute")
        for key, op in (("min",min),("max",max)):
            if key in acc:
                declared = acc[key]
                require(len(declared)==width and all(type(x) in (float,int) for x in declared)
                        and fmt.unpack(fmt.pack(*declared))==tuple(map(op,zip(*rows))),
                        "accessor bounds")
        cache[index] = rows
        return rows
    return doc,read


def vector(values, size):
    require(len(values)==size and all(type(x) in (float,int) and math.isfinite(x)
                                      for x in values), "invalid transform")
    return values


def bindings(doc, read):
    # Stage 1 specifies local translations and inverse world translations.
    nodes = doc["nodes"]
    roots = at(doc["scenes"],doc.get("scene",0))["nodes"]
    world, parent = {}, {}
    queue = [(root,None) for root in roots]
    while queue:
        i,p = queue.pop()
        node = at(nodes,i)
        require(i not in world, "cycle or repeated node")
        require(not any(k in node for k in ("matrix","rotation","scale")), "nontranslation node")
        xyz = vector(node.get("translation",(0,0,0)),3)
        base = world[p] if p is not None else (0,0,0)
        world[i] = tuple(x+y for x,y in zip(base,xyz))
        parent[i] = p
        queue.extend((child,i) for child in node.get("children",[]))
    require(len(world)==len(nodes), "unreachable nodes")
    sizes = []
    for skin in doc["skins"]:
        joints = skin["joints"]
        require(joints and len(set(joints))==len(joints), "empty or duplicate joints")
        for j in joints:
            at(nodes,j)
            require("mesh" not in nodes[j], "mesh as joint")
        joint_set = set(joints)
        roots = [j for j in joints if parent[j] not in joint_set]
        require(len(roots)==1 and skin.get("skeleton",roots[0])==roots[0], "joint root")
        matrices = read(skin["inverseBindMatrices"],"MAT4")
        require(len(matrices)==len(joints), "bind count")
        for j,matrix in zip(joints,matrices):
            x,y,z = world[j]
            expected = (1,0,0,0, 0,1,0,0, 0,0,1,0, -x,-y,-z,1)
            require(all(abs(a-b)<=2e-5+abs(b)*1.2e-7 for a,b in zip(matrix,expected)),
                    "inverse bind")
        sizes.append(len(joints))
    return world,sizes


def _decoded(data, cap=None):
    doc,read = decode(data)
    if cap is not None:
        require(type(cap) is int and cap>0,"triangle cap")
        count = 0
        for node in doc["nodes"]:
            if "mesh" in node:
                for prim in at(doc["meshes"],node["mesh"])["primitives"]:
                    count += natural(at(doc["accessors"],prim["indices"])["count"])
        require(count<=3*cap, f"triangle cap exceeded: {count//3} > {cap}")
    world,sizes = bindings(doc,read)
    lookup, weights, weld, materials = {}, [], [], []
    points, normals, faces, labels = [], [], [], []
    offsets, meshes, skins = {}, set(), set()
    for node_id,node in enumerate(doc["nodes"]):
        if "mesh" not in node:
            continue
        require(world[node_id]==(0,0,0), "transformed mesh")
        mesh = at(doc["meshes"],node["mesh"])
        joint_count = at(sizes,node["skin"])
        meshes.add(node["mesh"])
        skins.add(node["skin"])
        require(mesh["primitives"], "empty mesh")
        for pi,prim in enumerate(mesh["primitives"]):
            require(prim.get("mode",4)==4 and "targets" not in prim, "triangle mode")
            attrs = prim["attributes"]
            pos = attrs["POSITION"]
            xyz = read(pos,"VEC3")
            acc = doc["accessors"][pos]
            require("min" in acc and "max" in acc, "missing position bounds")
            ns = read(attrs["NORMAL"],"VEC3")
            js = read(attrs["JOINTS_0"],"VEC4",(5121,5123))
            ws = read(attrs["WEIGHTS_0"],"VEC4")
            for semantic,index in attrs.items():
                require(semantic in ("JOINTS_0","WEIGHTS_0") or
                        not semantic.startswith(("JOINTS_", "WEIGHTS_")), "extra skin set")
                rows = read(index,components=(5121,5123,5126))
                require(len(rows)==len(xyz), "attribute count")
                if semantic=="COLOR_0":
                    require(len(rows[0]) in (3,4) and all(0<=x<=1 for r in rows for x in r),
                            "vertex color")
            key = (node_id,pos)
            signature = (attrs["NORMAL"],attrs["JOINTS_0"],attrs["WEIGHTS_0"])
            if key not in offsets:
                for n,j,w in zip(ns,js,ws):
                    require(abs(math.hypot(*n)-1)<=1e-4, "normal length")
                    require(max(j)<joint_count, "skin joint index")
                    active = [k for k,x in zip(j,w) if x>0]
                    require(min(w)>=0 and max(w)<=1 and abs(sum(w)-1)<=1e-5 and
                            len(set(active))==len(active), "skin weights")
                palette = doc["skins"][node["skin"]]["joints"]
                for p,j,w in zip(xyz,js,ws):
                    influence = tuple(sorted((palette[k],value) for k,value in zip(j,w) if value))
                    physical = lookup.setdefault(p,len(lookup))
                    if physical==len(weights):
                        weights.append(influence)
                    else:
                        require(influence==weights[physical], "seam weights")
                    weld.append(physical)
                offsets[key] = len(points),signature
                points.extend(xyz)
                normals.extend(ns)
            base,prior = offsets[key]
            require(prior==signature, "inconsistent shared attributes")
            indices = read(prim["indices"],"SCALAR",(5121,5123,5125))
            require(len(indices)%3==0 and max(indices)[0]<len(xyz), "triangle indices")
            materials.extend([prim.get("material")]*(len(indices)//3))
            for start in range(0,len(indices),3):
                faces.append(tuple(base+r[0] for r in indices[start:start+3]))
                labels.append((node_id,pi,start//3))
    require(len(meshes)==len(doc["meshes"]) and len(skins)==len(sizes), "unbound resource")
    require(len({i for face in faces for i in face})==len(points), "unused vertex")
    return dict(positions=points,normals=normals,faces=faces,labels=labels,weld=weld,
                physical=list(lookup),joints=sum(sizes),materials=materials)


def decoded(data):
    """Expose the unwelded triangles in GLB order and their exact position map."""
    try:
        return _decoded(data)
    except (KeyError,IndexError,TypeError,AttributeError,OverflowError,struct.error,
            RecursionError,UnicodeError) as exc:
        raise ValueError("malformed GLB") from exc


def _topology(model):
    points, raw = model["physical"],model["faces"]
    weld = model["weld"]
    faces = [tuple(weld[i] for i in face) for face in raw]
    components = surface(points,model["normals"],faces,model["labels"],corner_ids=raw)
    return dict(vertices=len(weld),triangles=len(faces),components=components,
                joints=model["joints"],bounds=[(min(v),max(v)) for v in zip(*points)])


def inspect(data):
    return _topology(decoded(data))


def validate(data: bytes):
    """Raise ValueError for invalid stage-1 GLB. Return decoded counts and bounds."""
    try:
        return inspect(data)
    except (KeyError,IndexError,TypeError,AttributeError,OverflowError,struct.error,
            RecursionError,UnicodeError) as exc:
        raise ValueError("malformed GLB") from exc


def _plan_limits(plan):
    """Independent post-export check. C17 must still run preflight before meshing."""
    parts = plan["parts"]
    require(isinstance(parts,list) and parts, "empty plan")
    ids = set()
    lo = [math.inf]*3
    hi = [-math.inf]*3
    diameter = 0.
    for part in parts:
        name = part["id"]
        require(type(name) is str and name and name not in ids, "part identity")
        require(part["parent"] is None or part["parent"] in ids, "part hierarchy")
        ids.add(name)
        require(len(part["points"])==len(part["radii"])>=2, "plan stations")
        for p,r in zip(part["points"],part["radii"]):
            for k,x in enumerate(vector(p,3)):
                lo[k] = min(lo[k],x)
                hi[k] = max(hi[k],x)
            diameter = max(diameter,2*max(vector(r,2)))
    extent = max(diameter,*sub(hi,lo))
    require(math.isfinite(extent), "plan extent")
    limit = max(.00002,.00002*extent)
    for part in parts:
        for i,r in enumerate(part["radii"]):
            thickness = 2*min(r)
            if thickness < limit:
                raise ValueError(f"part {part['id']} station {i} thickness {thickness} below {limit}")
    return ids,extent,limit


def _maps(data, plan, audit, model, ids):
    require(audit["schema"]=="ms10q/1", "audit schema")
    require(hashlib.sha256(data).hexdigest()==audit["sha256"], "GLB digest")
    canonical = json.dumps(plan,sort_keys=True,separators=(",",":"),allow_nan=False).encode()
    require(hashlib.sha256(canonical).hexdigest()==audit["planSha256"], "plan digest")
    parts = audit["faceParts"]
    require(type(parts) is list and len(parts)==len(model["faces"]), "face map count")
    require(all(type(key) is str and key in ids for key in parts), "unknown face owner")
    require(set(parts)==ids, "missing part patch")
    materials = audit["faceMaterials"]
    require(type(materials) is list and all(type(i) is int and i>=0 for i in materials)
            and materials==model["materials"], "material map")
    require(type(audit["joins"]) is list, "join map")
    # No inferred crease at material boundaries. Only accept an explicit
    # matching input map, never a post-meshing exemption from the audit alone.
    sharp = audit["sharpEdges"]
    require(type(sharp) is list and sharp==plan.get("sharpEdges",[])==[], "unregistered sharp edge")


@lru_cache(maxsize=None)
def _owner(name):
    """Load a pinned sibling test even when the caller uses spec_from_file_location."""
    path = Path(__file__).with_name("morphospace_"+name+".py")
    if name=="pbrcheck" and not path.is_file():
        path = path.with_name("morphospace_materials.py")
    require(path.is_file(), "missing Q1 validator: "+name)
    spec = importlib.util.spec_from_file_location(path.stem,path)
    module = importlib.util.module_from_spec(spec)
    # Owner validators may import the shared decoder from a standalone script.
    sys.path.insert(0,str(path.parent))
    try:
        spec.loader.exec_module(module)
    finally:
        sys.path.pop(0)
    return module


def _q1(data, plan, audit, cap, expected):
    ids,extent,limit = _plan_limits(plan)
    model = _decoded(data,cap)
    result = _topology(model)
    _maps(data,plan,audit,model,ids)
    smooth = _owner("smooth").validate(model["positions"],model["normals"],
                                       model["faces"],audit["sharpEdges"])
    seams = len(model["positions"])-len(model["physical"])
    del model
    detail = _owner("detail").validate(data,plan,audit)
    materials = _owner("pbrcheck")
    pbr = (materials.validate(data,plan,audit) if expected is None else
           materials.validate(data,plan,audit,expected=expected))
    for report in (smooth,detail,pbr):
        require(isinstance(report,dict) and report and report.get("ok",True) is True,
                "incomplete Q1 report")
    return dict(result,cap=cap,D=extent,thickness_limit=limit,seam_copies=seams,
                smooth=smooth,detail=detail,pbr=pbr,sha256=audit["sha256"])


def validate_q1(data, plan, audit, cap, *, expected=None):
    """C17 Q1/1. expected supplies C10's independently resolved materials if available."""
    try:
        require(type(cap) is int and cap>0, "triangle cap")
        return _q1(data,plan,audit,cap,expected)
    except (ImportError,KeyError,IndexError,TypeError,AttributeError,OverflowError,
            struct.error,RecursionError,UnicodeError) as exc:
        raise ValueError("invalid or incomplete Q1 inputs") from exc


def negative_controls(staircase, missing_part):
    """Run both closed GLB fixtures. An unrelated failure is not a detection."""
    for args, reason in ((staircase,"staircase"),(missing_part,"missing part patch")):
        validate(args[0])
        try:
            validate_q1(*args)
        except ValueError as exc:
            if reason not in str(exc):
                raise AssertionError("unexpected failure for "+reason) from exc
        else:
            raise AssertionError("undetected "+reason)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("assets",nargs="+",help="GLB file(s), or - for stdin")
    failed = False
    for i,name in enumerate(parser.parse_args().assets):
        try:
            blob = sys.stdin.buffer.read() if name=="-" else Path(name).read_bytes()
            print(json.dumps(dict(asset=i,**validate(blob))))
        except (ValueError,OSError) as exc:
            failed = True
            print(json.dumps(dict(asset=i,error=str(exc) if isinstance(exc,ValueError) else "read error")))
    return int(failed)


if __name__=="__main__":
    sys.exit(main())
