"""Rotation-minimising sections of an open polyline. No surface or cap generation.
GPU-TWIN: exempt — offline asset preparation from one immutable plan.
"""
from math import fsum, atan2, ceil, cos, hypot, isfinite, log2, pi, sin, tau, ulp
from sys import float_info

_AXES = ((1., 0., 0.), (0., 1., 0.), (0., 0., 1.))


def _vec(p, n):
    if (not isinstance(p, (list, tuple)) or len(p) != n or
            any(type(x) not in (int, float) or not -1e9 <= x <= 1e9 for x in p)):
        raise ValueError("invalid section vector")
    return tuple(p)


def _dot(a, b):
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]


def _cross(a, b):
    return a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]


def _unit(a):
    d = hypot(*a)
    if not d or not isfinite(d):
        raise ValueError("undefined axis")
    if d < float_info.min:
        # A rounded subnormal norm may lose even the leading bit of precision.
        scale = max(map(abs, a))
        return _unit(tuple(x/scale for x in a))
    return a[0]/d, a[1]/d, a[2]/d


def _stations(part):
    if not isinstance(part, dict):
        raise ValueError("invalid part")
    p, r = part.get("points"), part.get("radii")
    if not (isinstance(p, list) and isinstance(r, list) and len(p) == len(r) >= 2):
        raise ValueError("invalid stations")
    return p, r


def validate(plan):
    """Check all thicknesses against one global D before any construction."""
    if not isinstance(plan, dict) or not isinstance(plan.get("parts"), list) or not plan["parts"]:
        raise ValueError("empty plan")
    ids = set()
    lo, hi = [float("inf")]*3, [-float("inf")]*3
    d = 0.
    for part in plan["parts"]:
        p, r = _stations(part)
        name = part.get("id")
        if not isinstance(name, str) or not name or name in ids:
            raise ValueError("invalid part id")
        ids.add(name)
        for i, point in enumerate(p):
            for j, x in enumerate(_vec(point, 3)):
                lo[j] = min(lo[j], x)
                hi[j] = max(hi[j], x)
            d = max(d, 2*max(_vec(r[i], 2)))
    d = max(d, *(b-a for a, b in zip(lo, hi)))
    limit = max(2e-5, 2e-5*d)
    for part in plan["parts"]:
        for i, radii in enumerate(part["radii"]):
            thickness = 2*min(radii)
            if thickness < limit:
                raise ValueError(f"part={part['id']} station={i} thickness={thickness!r} limit={limit!r}")
    return d


def _basis(t, hint):
    v = _cross(t, hint)
    if 0 < hypot(*v) < 1e-6:
        # Products of nearly parallel components can cancel before normalization.
        from fractions import Fraction
        v = tuple(map(float, _cross(tuple(map(Fraction, t)), tuple(map(Fraction, hint)))))
    if hypot(*v) <= 1e-12:
        v = _cross(t, min(_AXES, key=lambda a: abs(_dot(a, t))))
    v = _unit(v)
    return _unit(_cross(v, t)), v, t


def _transport(frame, target):
    u, _, t = frame
    axis = _cross(t, target)
    sine, cosine = hypot(*axis), _dot(t, target)
    if sine <= 1e-14:
        if cosine < 0:
            raise ValueError("antiparallel tangents")
        return _basis(target, u)
    k = _unit(axis)
    w = _cross(k, u)
    scale = _dot(k, u)*(1-cosine)
    return _basis(target, tuple(cosine*x+sine*y+scale*z for x,y,z in zip(u,w,k)))


def _bisect(a, b):
    mid = tuple(x+y for x,y in zip(a,b))
    if hypot(*mid) <= 1e-12:
        raise ValueError("axis reversal")
    return _unit(mid)


def tangents(part):
    """Use one tangent across roundoff-sized steps. Keep every station."""
    p, r = _stations(part)
    for point, radii in zip(p,r):
        _vec(point,3)
        if min(_vec(radii,2)) <= 0:
            raise ValueError("nonpositive radius")
    steps = [tuple(y-x for x,y in zip(a,b)) for a,b in zip(p,p[1:])]
    lengths = [hypot(*step) for step in steps]
    if not min(lengths):
        raise ValueError("undefined axis")
    # Direction conditioning only. Do not modify the samples or thickness.
    scale = max(max(lengths), max(max(map(abs, point)) for point in p))
    noise = 64 * ulp(scale)
    resolved = [i for i,d in enumerate(lengths) if d > noise]
    if not resolved:
        resolved = range(len(steps))

    # Bisect the same pair on either traversal. The first and last resolved
    # directions extend to the respective ends even for a run of tiny steps.
    first = resolved[0]
    prev = _unit(steps[first])
    result = [prev] * (first+1)
    for i in resolved[1:]:
        direction = _unit(steps[i])
        result.extend([_bisect(prev, direction)] * (i-first))
        first, prev = i, direction
    result.extend([prev] * (len(steps)-first))
    return result


def frames(part):
    """Transport a right-handed frame along all station tangents."""
    directions = tangents(part)
    hint = _unit(_vec(part.get("up", _AXES[0]), 3))
    result = [_basis(directions[0], hint)]
    for target in directions[1:]:
        result.append(_transport(result[-1], target))
    return result


def _angle(a,b):
    return atan2(hypot(*_cross(a,b)),_dot(a,b))


def sample(part, i, f, basis=None):
    """Linear centre and radii, shortest-arc tangent interpolation."""
    p, r = _stations(part)
    if (type(i) is not int or not 0 <= i < len(p)-1 or
            type(f) not in (int,float) or not 0 <= f <= 1):
        raise ValueError("invalid sample")
    if basis is None:
        basis = frames(part)
    if len(basis) != len(p):
        raise ValueError("inconsistent frames")
    if f in (0,1):
        j = i+int(f)
        return tuple(p[j]), tuple(r[j]), basis[j]
    a,b = basis[i][2],basis[i+1][2]
    angle = _angle(a,b)
    tangent = a if angle <= 1e-14 else _unit(tuple(
        sin((1-f)*angle)*x+sin(f*angle)*y for x,y in zip(a,b)))
    def mix(seq):
        return tuple((1-f)*x+f*y for x,y in zip(seq[i],seq[i+1]))
    return mix(p), mix(r), _transport(basis[i],tangent)


def _directions(radii, count):
    if count is not None:
        if type(count) is not int or not 3 <= count <= 65536:
            raise ValueError("invalid ring count")
        if count % 2:
            return [(cos(tau*i/count),sin(tau*i/count)) for i in range(count)]
        half = [(0.,1.) if 4*i == count else (cos(tau*i/count),sin(tau*i/count))
                for i in range(count//2)]
        return half + [(-x,-y) for x,y in half]
    # Parameter and normal angle each need coverage. Refine the extrema
    # of aspect ratio once per part, so corresponding rays share indices.
    ratios = [a/b for a,b in radii]
    low, high = min(ratios), max(ratios)
    angles = []
    def refine(a,b):
        # The maximum change in atan(q*tan(theta)) over q occurs at
        # q=1/sqrt(tan(a)*tan(b)), restricted to the part's aspect range.
        q = high if a == 0 else low if b == pi/2 else min(high,max(low,
            ((cos(a)*cos(b))/(sin(a)*sin(b)))**.5))
        lo = atan2(q*sin(a),cos(a))
        hi = pi/2 if b==pi/2 else atan2(q*sin(b),cos(b))
        if hi-lo <= pi/7.5:
            angles.append(a)
            return
        phi = (lo+hi)/2
        mid = atan2(sin(phi),q*cos(phi))
        if not a < mid < b:
            raise ValueError("unrepresentable ellipse spacing")
        refine(a,mid)
        refine(mid,b)
    for i in range(4):
        refine(i*pi/8,(i+1)*pi/8)
    quarter = [(cos(x),sin(x)) for x in sorted(angles)]
    half = quarter+[(0.,1.)]+[(-x,y) for x,y in reversed(quarter[1:])]
    return half+[(-x,-y) for x,y in half]


def _points(center,radii,frame,directions):
    u,v,_ = frame
    a,b = radii
    return [tuple(fsum((o,(a*x)*s,(b*y)*t)) for o,s,t in zip(center,u,v)) for x,y in directions]


def ring(center, radii, frame, count=None):
    _vec(center,3)
    if min(_vec(radii,2)) <= 0:
        raise ValueError("nonpositive radius")
    if not isinstance(frame,(tuple,list)) or len(frame)!=3:
        raise ValueError("invalid frame")
    u,v,t = (_vec(x,3) for x in frame)
    if (max(abs(hypot(*x)-1) for x in frame)>1e-10 or
            max(abs(_dot(x,y)) for x,y in ((u,v),(v,t),(t,u)))>1e-10 or
            _dot(_cross(u,v),t)<1-1e-10):
        raise ValueError("invalid basis")
    return _points(center,radii,frame,_directions([radii],count))


def rings(part, count=None):
    basis = frames(part)
    radii = part["radii"]
    directions = _directions(radii,count)
    out = []
    def add(i,f):
        center,r,frame = sample(part,i,f,basis)
        out.append(dict(station=i+f,center=center,radii=r,frame=frame,
                        points=_points(center,r,frame,directions)))
    add(0,0.)
    for i,(a,b) in enumerate(zip(radii,radii[1:])):
        turn = _angle(basis[i][2],basis[i+1][2])
        change = max(abs(log2(x)-log2(y)) for x,y in zip(a,b))
        steps = max(1,ceil(turn/(pi/12)),ceil(change))
        for j in range(1,steps+1):
            add(i,j/steps)
    return out


def sections(part, count=None):
    return [s["points"] for s in rings(part,count)]


def build(part):
    """C17 station records. Import with 'from . import sections as frames'."""
    basis = frames(part)
    return [dict(center=list(p), radii=list(r), u=list(u), v=list(v), t=list(t))
            for p,r,(u,v,t) in zip(part["points"],part["radii"],basis)]


def terminal(part, end, basis=None):
    """Return center, semiaxes, (u,v,t) at an original end, t along the axis."""
    if type(end) is not int or end not in (0, 1):
        raise ValueError("invalid terminal")
    points, _ = _stations(part)
    return sample(part, len(points)-2 if end else 0, end, basis)
