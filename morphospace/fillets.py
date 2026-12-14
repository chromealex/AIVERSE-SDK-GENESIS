"""R2 geometric collars on welded owner boundaries, before normals and UV.
GPU-TWIN: exempt — offline asset authoring only, no simulation state.
"""
from collections import defaultdict
from math import atan2, ceil, dist, hypot, pi
from struct import Struct

_XYZ = Struct("<3f")


def _pack(p):
    return list(_XYZ.unpack(_XYZ.pack(*p)))


def _sub(a,b):
    return [x-y for x,y in zip(a,b)]


def _dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def _cross(a,b):
    x,y,z = a
    u,v,w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def _unit(a):
    d = hypot(*a)
    if not d:
        raise ValueError("collapsed collar direction")
    return [x/d for x in a]


def _normal(xyz,face):
    a,b,c = (xyz[i] for i in face)
    return _cross(_sub(b,a),_sub(c,a))


def _round(plan,surface):
    if surface["sharp_edges"]:
        raise ValueError("sharp exemption")
    xyz = [_pack(p) for p in surface["positions"]]
    colors = list(surface["colors"])
    it = iter(surface["indices"])
    faces = list(zip(it,it,it,strict=True))
    owners = surface["face_parts"]
    radii = {p["id"]:min(min(r) for r in p["radii"]) for p in plan["parts"]}
    if not faces or len(faces)!=len(owners) or set(owners)!=set(radii):
        raise ValueError("collar coverage")
    seams, active = {}, set()
    for join in surface["attachments"]:
        loop = join["boundary"]
        if len(set(loop))!=len(loop) or len(loop)<3:
            raise ValueError("invalid collar loop")
        active.update(loop)
        for a,b in zip(loop,loop[1:]+loop[:1]):
            edge = min(a,b),max(a,b)
            if edge in seams:
                raise ValueError("overlapping collars")
            seams[edge] = {join["parent"],join["child"]}

    # For each hinge, project the two opposite vertices perpendicular
    # to the hinge. These are unit inward rays in the incident sheets.
    sides = defaultdict(dict)
    depths = {}
    clearance = {}
    for face, owner in zip(faces,owners):
        for j,x in enumerate(face):
            if x not in active:
                continue
            y,z = face[j-1],face[j-2]
            edge = min(x,y),max(x,y)
            alt = hypot(*_normal(xyz,face))/dist(xyz[y],xyz[z])
            clearance[x] = min(clearance.get(x,alt),alt,radii[owner])
            if edge in seams:
                if owner in sides[edge]:
                    raise ValueError("repeated collar side")
                t = _unit(_sub(xyz[y],xyz[x]))
                v = _sub(xyz[z],xyz[x])
                foot = _dot(v,t)
                ray = [a-foot*b for a,b in zip(v,t)]
                depths[edge] = min(depths.get(edge,hypot(*ray)),hypot(*ray))
                sides[edge][owner] = _unit(ray)
    if not seams:
        return dict(surface,positions=xyz,colors=colors)

    guide = defaultdict(list)
    width = {}
    angle = 0.
    for e,labels in seams.items():
        if labels!=sides[e].keys() or len(labels)!=2:
            raise ValueError("collar incidence")
        a,b = sides[e].values()
        turn = atan2(hypot(*_cross(a,b)),-_dot(a,b))
        angle = max(angle,turn)
        for x in e:
            width[x] = min(width.get(x,depths[e]),depths[e])
            guide[x].append([i+j for i,j in zip(a,b)])
    # Use projected hinge depth for support, not the height opposite
    # an unrelated diagonal. The displacement is still bounded by
    # a quarter of the smallest incident altitude and owner radius.
    # For symmetric rays a,b and setback h the centre of the quadratic
    # Bezier (h*a,0,h*b) is h*(a+b)/4. Average adjacent guides at a
    # shared station. Limit support by triangle altitude and both owners.
    # Row count is a sampling target only. Q1 measures actual triangles.
    steps = max(2,ceil(angle/(pi/9)))
    pos = list(xyz)
    delta = {}
    for x,rows in guide.items():
        h = .25*min(width[x],clearance[x]*2)
        delta[x] = [h*sum(c)/(4*len(rows)) for c in zip(*rows)]
        pos[x] = _pack([a+b for a,b in zip(xyz[x],delta[x])])

    # Bound tangential drift relative to the altitude of every
    # incident triangle. The quadratic profile has slope at most 2
    # in normalized coordinates. Retain the packed orientation test.
    for tri in faces:
        if active.isdisjoint(tri):
            continue
        n = _unit(_normal(xyz,tri))
        for x in tri:
            if x in delta:
                d = delta[x]
                tangential = hypot(*_sub(d,[a*_dot(n,d) for a in n]))
                bound = .25*clearance[x]/4
                if tangential > bound:
                    delta[x] = [a*bound/tangential for a in d]
                    pos[x] = _pack([a+b for a,b in zip(xyz[x],delta[x])])

    spokes = {}
    def band(x,y):
        if (x,y) in spokes:
            return spokes[x,y]
        # A common barycentric coordinate keeps each row parallel to
        # its opposite edge in the unrounded triangle, even on slivers.
        reach = .25
        ids = [x]
        for j in range(1,steps+1):
            t = j/steps
            w = reach*t
            ids.append(len(pos))
            pos.append(_pack([a+w*(b-a)+(1-t)**2*d
                              for a,b,d in zip(xyz[x],xyz[y],delta[x])]))
            colors.append([a+w*(b-a) for a,b in zip(colors[x],colors[y])])
        ids.append(y)
        spokes[x,y] = ids
        return ids

    idx,labels = [],[]
    for face,owner in zip(faces,owners):
        count = sum(x in active for x in face)
        if count in (0,3):
            strip = [face]
        else:
            k = next(i for i,x in enumerate(face) if (x in active)==(count==1))
            a,b,c = face[k:]+face[:k]
            if count == 1:
                l,r = band(a,b),band(a,c)
            else:
                l,r = band(b,a)[::-1],band(c,a)[::-1]
            strip = [(a,l[1],r[1])]
            for j in range(1,len(l)-1):
                u,v,w,z = l[j],l[j+1],r[j+1],r[j]
                if dist(pos[u],pos[w]) <= dist(pos[v],pos[z]):
                    strip.extend(((u,v,w),(u,w,z)))
                else:
                    strip.extend(((u,v,z),(v,w,z)))
        original = _normal(xyz,face)
        for tri in strip:
            if _dot(original,_normal(pos,tri)) <= 0:
                raise ValueError("collar inversion or collapse")
            idx.extend(tri)
            labels.append(owner)
    if len(set(map(tuple,pos)))!=len(pos):
        raise ValueError("collar duplicate")
    return dict(surface,positions=pos,colors=colors,indices=idx,face_parts=labels)


def round_joins(plan,surface):
    """Return a refined C7 surface. mesh.finish and Q1 are mandatory."""
    try:
        return _round(plan,surface)
    except (ArithmeticError,KeyError,IndexError,TypeError) as exc:
        raise ValueError("invalid collar input") from exc
