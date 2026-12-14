"""R4 transported ellipse field in metres, negative inside. Not an exact SDF.

GPU-TWIN: exempt — offline asset preparation from an immutable plan.
"""
from math import atan2, cos, dist, hypot, inf, isfinite, nextafter, sin
from .. import sections


def _segment(part, frames, lengths, i):
    a,b = map(tuple, part["points"][i:i+2])
    r,s = map(tuple, part["radii"][i:i+2])
    t = sections._unit(tuple(y-x for x,y in zip(a,b)))
    u,v,_ = sections._transport(frames[i], t)
    end = sections._transport(frames[i+1], t)[0]
    twist = atan2(sections._dot(end,v), sections._dot(end,u))
    # Each cross section and each half-ellipsoid fits in a ball of
    # this radius at a point on the segment. Round bounds outwards.
    pad = max(*r,*s)
    lo = tuple(nextafter(min(x,y)-pad,-inf) for x,y in zip(a,b))
    hi = tuple(nextafter(max(x,y)+pad,inf) for x,y in zip(a,b))
    left = min(min(r), lengths[i-1]/2) if i else None
    right = min(min(s), lengths[i+1]/2) if i+1<len(lengths) else None
    if left == 0 or right == 0:
        raise ValueError("unrepresentable interior cap")
    return dict(owner=part["id"], lo=lo, hi=hi, radius=min(*r,*s),
                _data=(a,b,t,u,v,twist,r,s,lengths[i],left,right))


def prepare(plan):
    """Compile one record per adjacent pair in immutable plan order."""
    try:
        sections.validate(plan)
        result = []
        seen = {None}
        for part in plan["parts"]:
            if part.get("parent") not in seen:
                raise ValueError("invalid hierarchy")
            seen.add(part["id"])
            frames = sections.frames(part)
            points = part["points"]
            lengths = list(map(dist,points,points[1:]))
            result.extend(_segment(part,frames,lengths,i) for i in range(len(lengths)))
        return result
    except (TypeError, KeyError, IndexError, OverflowError) as exc:
        raise ValueError("invalid sweep") from exc


def _flat(radial, axial):
    if radial > 0 and axial > 0:
        return hypot(radial,axial)
    return max(radial,axial)


def distance(primitive,p):
    """Continuous signed proxy. AABB distance is a lower bound outside only."""
    if not isinstance(p,(tuple,list)) or len(p)!=3 or not all(
            type(x) in (float,int) and isfinite(x) for x in p):
        raise ValueError("invalid field position")
    a,b,t,u,v,twist,r,s,length,left,right = primitive["_data"]
    x,y,z = p[0]-a[0],p[1]-a[1],p[2]-a[2]
    h = x*t[0]+y*t[1]+z*t[2]
    # Relative to the second centre to avoid cancellation at the end.
    k = (p[0]-b[0])*t[0]+(p[1]-b[1])*t[1]+(p[2]-b[2])*t[2]
    f = min(1.,max(0.,h/length))
    dx = x*u[0]+y*u[1]+z*u[2]
    dy = x*v[0]+y*v[1]+z*v[2]
    if twist:
        c,d = cos(f*twist),sin(f*twist)
        dx,dy = c*dx+d*dy,c*dy-d*dx
    rx = (1-f)*r[0]+f*s[0]
    ry = (1-f)*r[1]+f*s[1]
    cap = 0.
    if left is not None and h<0:
        cap = -h/left
    if right is not None and k>0:
        cap = k/right
    value = (hypot(dx/rx,dy/ry,cap)-1)*min(rx,ry)
    if left is None:
        value = _flat(value,-h)
    if right is None:
        value = _flat(value,k)
    lo,hi = primitive["lo"],primitive["hi"]
    if not (lo[0]<=p[0]<=hi[0] and lo[1]<=p[1]<=hi[1] and lo[2]<=p[2]<=hi[2]):
        value = max(value,hypot(*(max(l-q,q-b,0.) for q,l,b in zip(p,lo,hi))))
    if not isfinite(value):
        raise ValueError("nonfinite field")
    return value
