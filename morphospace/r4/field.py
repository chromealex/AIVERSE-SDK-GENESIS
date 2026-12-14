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


# R4.2 additions. The prepared binary64 coefficients above are the data.
# Intervals bound the real continuation, not a Euclidean distance function.
def _out(a,b):
    low,high = nextafter(a,-inf),nextafter(b,inf)
    if not (isfinite(low) and isfinite(high) and low<=high):
        raise ArithmeticError("unbounded interval")
    return low,high


def _add(a,b):
    return _out(a[0]+b[0],a[1]+b[1])


def _mul(a,b):
    corners = a[0]*b[0],a[0]*b[1],a[1]*b[0],a[1]*b[1]
    return _out(min(corners),max(corners))


def _times(a,k):
    x,y = a[0]*k,a[1]*k
    return _out(min(x,y),max(x,y))


def _over(a,b):
    if b[0]<=0:
        raise ArithmeticError("unresolved divisor")
    return _out(a[0]/(b[1] if a[0]>=0 else b[0]),
                a[1]/(b[0] if a[1]>=0 else b[1]))


def _dot_range(box,t):
    x,y,z = (_times(v,k) for v,k in zip(box,t))
    return _add(_add(x,y),z)


def _norm(*components):
    # CPython >= 3.10 hypot: < 1 ulp. Include exponent transitions.
    small = hypot(*(max(0.,x,-y) for x,y in components))
    large = hypot(*(max(-x,y) for x,y in components))
    return _out(*_out(small,large))


def _rotation(angle):
    # Midpoint Taylor series and the derivative bound on the interval.
    # Both remainders <= 3.15**33 / 33! < 4e-21. Include rounding
    # throughout the recurrence. The point API also encloses libm output.
    a,b = angle
    m = (a+b)*.5
    if abs(m)>3.15:
        raise ArithmeticError("angle domain")
    width = nextafter(max(m-a,b-m),inf)
    pad = nextafter(width+4e-21,inf)
    cosine = term = (1.,1.)
    sine = (0.,0.)
    for j in range(1,33):
        term = _over(_times(term,m),(j,j))
        signed = term if j%4<2 else (-term[1],-term[0])
        if j%2:
            sine = _add(sine,signed)
        else:
            cosine = _add(cosine,signed)
    return _add(cosine,(-pad,pad)),_add(sine,(-pad,pad))


def _radius(f,start,end):
    # Natural interval evaluation covers independently rounded operations.
    # Bound further by the exact convex hull with a rounding allowance:
    # at most three roundings along either nonnegative product/sum path.
    complement = _out(1-f[1],1-f[0])
    low,high = _add(_times(complement,start),_times(f,end))
    a,b = min(start,end),max(start,end)
    # Prepared radii >= 1e-5. Products that underflow contribute less
    # than one ulp of the minimum radius.
    return max(low,a*(1-2**-49)),min(high,b*(1+2**-49))


def _combine(radial,axial):
    # _flat is increasing in both arguments in every quadrant.
    return _out(*_out(_flat(radial[0],axial[0]),_flat(radial[1],axial[1])))


def _range(primitive,lo,hi):
    a,b,t,u,v,twist,r,s,length,left,right = primitive["_data"]
    def offset(origin):
        return [_out(x-o,y-o) for x,y,o in zip(lo,hi,origin)]
    x = offset(a)
    h = _dot_range(x,t)
    k = _dot_range(offset(b),t)
    f = tuple(min(1.,max(0.,q)) for q in _over(h,(length,length)))
    dx,dy = _dot_range(x,u),_dot_range(x,v)
    if twist:
        c,d = _rotation(_times(f,twist))
        dx,dy = (_add(_mul(c,dx),_mul(d,dy)),
                 _add(_mul(c,dy),_mul(d,(-dx[1],-dx[0]))))
    rx,ry = (_radius(f,i,j) for i,j in zip(r,s))
    cap = (0.,0.)
    if left is not None and h[0]<0:
        cap = _out(max(0.,-h[1])/left,-h[0]/left)
    if right is not None and k[1]>0:
        other = _out(max(0.,k[0])/right,k[1]/right)
        # R4 assigns the right cap last whenever k > 0.
        cap = other if k[0]>0 else (0.,max(cap[1],other[1]))
    norm = _norm(_over(dx,rx),_over(dy,ry),cap)
    value = _mul(_add(norm,(-1.,-1.)),tuple(map(min,rx,ry)))
    if left is None:
        value = _combine(value,(-h[1],-h[0]))
    if right is None:
        value = _combine(value,k)
    support = tuple(zip(lo,hi,primitive["lo"],primitive["hi"]))
    if any(x<l or y>h for x,y,l,h in support):
        gap = _norm(*(_out(max(l-y,x-h,0.),max(l-x,y-h,0.)) for x,y,l,h in support))
        # A box touching support may still contain negative field values.
        value = (max(value[0],gap[0]) if gap[0]>0 else value[0],
                 max(value[1],gap[1]))
    return value


def _point(p):
    if not isinstance(p,(list,tuple)) or len(p)!=3:
        raise ValueError("invalid point")
    try:
        if all(type(x) in (float,int) and isfinite(x) and float(x)==x for x in p):
            return tuple(map(float,p))
    except OverflowError:
        pass
    raise ValueError("finite binary64 coordinates required")


def bounds(primitive,lo,hi):
    """Metre-valued enclosure over a closed box, including singleton boxes."""
    lo,hi = _point(lo),_point(hi)
    if any(x>y for x,y in zip(lo,hi)):
        raise ValueError("inverted box")
    try:
        return _range(primitive,lo,hi)
    except ArithmeticError:
        return -inf,inf


def witness(primitive,p):
    """A negative proxy alone is insufficient. Margin is not a step size."""
    p = _point(p)
    lower,upper = bounds(primitive,p,p)
    value = distance(primitive,p)
    lower,upper = min(value,lower),max(value,upper)
    open_box = all(l<x<h for l,x,h in zip(primitive["lo"],p,primitive["hi"]))
    kind = "inside" if open_box and upper<0 else "outside" if lower>0 else "unknown"
    return dict(kind=kind,value=value,lower=lower,upper=upper,
                margin=-upper if kind=="inside" else 0.)


def interior(primitive,p):
    return witness(primitive,p)["kind"]=="inside"
