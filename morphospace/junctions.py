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
