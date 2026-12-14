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


# R4.1: only observations of the frozen coefficients above. All interval
# endpoints are binary64. Indeterminate arithmetic disables certification.
def _out(lo, hi):
    if not (isfinite(lo) and isfinite(hi)):
        raise ArithmeticError("unbounded interval")
    a,b = nextafter(lo,-inf),nextafter(hi,inf)
    if not (isfinite(a) and isfinite(b)):
        raise ArithmeticError("unbounded rounding")
    return a,b


def _plus(x,y):
    return _out(x[0]+y[0],x[1]+y[1])


def _scale(x,s):
    a,b = x[0]*s,x[1]*s
    return _out(min(a,b),max(a,b))


def _product(x,y):
    corners = x[0]*y[0], x[0]*y[1], x[1]*y[0], x[1]*y[1]
    return _out(min(corners),max(corners))


def _ratio(x,y):
    if y[0]<=0:
        raise ArithmeticError("unresolved divisor")
    return _out(x[0]/(y[1] if x[0]>=0 else y[0]),
                x[1]/(y[0] if x[1]>=0 else y[1]))


def _dot_box(x,axis):
    a,b,c = (_scale(row,k) for row,k in zip(x,axis))
    return _plus(_plus(a,b),c)


def _norm_box(*args):
    # CPython >=3.10 hypot error below one ulp. Two outward steps also
    # cover a possible rounding at the exponent boundary.
    small = hypot(*(max(0.,lo,-hi) for lo,hi in args))
    large = hypot(*(max(-lo,hi) for lo,hi in args))
    return _out(*_out(small,large))


def _trig(theta):
    # Taylor to degree 32 at the midpoint. |mid| <= 3.15 and
    # 3.15**33/33! < 4e-21. Both derivatives are bounded by one.
    a,b = theta
    mid = (a+b)*.5
    if abs(mid)>3.15:
        raise ArithmeticError("angle domain")
    radius = nextafter(max(mid-a,b-mid),inf)
    pad = nextafter(radius+4e-21,inf)
    term = cosine = (1.,1.)
    sine = (0.,0.)
    for n in range(1,33):
        term = _ratio(_scale(term,mid),(n,n))
        signed = term if n%4<2 else (-term[1],-term[0])
        if n%2:
            sine = _plus(sine,signed)
        else:
            cosine = _plus(cosine,signed)
    return _plus(cosine,(-pad,pad)),_plus(sine,(-pad,pad))


def _flat_box(radial,axial):
    # The flat intersection function is monotone in each operand.
    return _out(*_out(_flat(radial[0],axial[0]),_flat(radial[1],axial[1])))


def _xyz(p):
    if not isinstance(p,(list,tuple)) or len(p)!=3:
        raise ValueError("invalid point")
    try:
        if all(type(x) in (float,int) and isfinite(x) and float(x)==x for x in p):
            return tuple(map(float,p))
    except OverflowError:
        pass
    raise ValueError("finite binary64 coordinates required")


def _enclose(primitive,lo,hi):
    a,b,t,u,v,twist,r,s,length,left,right = primitive["_data"]
    def offset(origin):
        return [_out(l-o,h-o) for l,h,o in zip(lo,hi,origin)]
    x = offset(a)
    h = _dot_box(x,t)
    k = _dot_box(offset(b),t)
    f = tuple(min(1.,max(0.,w)) for w in _ratio(h,(length,length)))
    dx,dy = _dot_box(x,u),_dot_box(x,v)
    if twist:
        c,d = _trig(_scale(f,twist))
        dx,dy = (_plus(_product(c,dx),_product(d,dy)),
                 _plus(_product(c,dy),_product(d,(-dx[1],-dx[0]))))
    def radius(i):
        # Linear in f. Bound the exact extrema and rounding in each
        # product independently, even for extreme taper ratios.
        def at(w):
            return _plus(_scale(_out(1-w,1-w),r[i]),_scale((w,w),s[i]))
        p,q = at(f[0]),at(f[1])
        return _out(min(p[0],q[0]),max(p[1],q[1]))
    rx,ry = radius(0),radius(1)
    cap = (0.,0.)
    if left is not None and h[0]<0:
        cap = _out(max(0.,-h[1])/left,-h[0]/left)
    if right is not None and k[1]>0:
        upper = _out(max(0.,k[0])/right,k[1]/right)
        cap = upper if k[0]>0 else (0.,max(cap[1],upper[1]))
    norm = _norm_box(_ratio(dx,rx),_ratio(dy,ry),cap)
    value = _product(_plus(norm,(-1.,-1.)),tuple(map(min,rx,ry)))
    if left is None:
        value = _flat_box(value,(-h[1],-h[0]))
    if right is None:
        value = _flat_box(value,k)
    gaps = [_out(max(l-y,x-h,0.),max(l-x,y-h,0.))
            for l,h,x,y in zip(primitive["lo"],primitive["hi"],lo,hi)]
    if any(x<l or y>h for x,y,l,h in zip(lo,hi,primitive["lo"],primitive["hi"])):
        g = _norm_box(*gaps)
        low = max(value[0],g[0]) if g[0]>0 else value[0]
        value = low,max(value[1],g[1])
    return value


def bounds(primitive,lo,hi):
    """Enclose the real field of frozen coefficients on a closed box."""
    lo,hi = _xyz(lo),_xyz(hi)
    if any(x>y for x,y in zip(lo,hi)):
        raise ValueError("inverted box")
    try:
        return _enclose(primitive,lo,hi)
    except ArithmeticError:
        return -inf,inf


def witness(primitive,p):
    """Prove sign at a point only. Margin is in field units, not clearance."""
    p = _xyz(p)
    lower,upper = bounds(primitive,p,p)
    value = distance(primitive,p)
    lower,upper = min(value,lower),max(value,upper)
    open_box = all(l<x<h for l,x,h in zip(primitive["lo"],p,primitive["hi"]))
    kind = "inside" if open_box and upper<0 else "outside" if lower>0 else "unknown"
    return dict(kind=kind,value=value,lower=lower,upper=upper,
                margin=-upper if kind=="inside" else 0.)


def classify(primitive,p):
    return witness(primitive,p)["kind"]


def interior(primitive,p):
    return classify(primitive,p)=="inside"
