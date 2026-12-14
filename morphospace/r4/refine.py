"""Conservative support refinement in metres for the offline R4 path.
GPU-TWIN: exempt — asset authoring only, outside engine simulation.
"""
from math import dist, inf, isfinite, nextafter, ulp
from fractions import Fraction


def _scalar(x):
    if type(x) not in (int, float) or (type(x) is int and x.bit_length()>1023) or not isfinite(x):
        raise ValueError("finite scalar required")
    return x


def _point(p):
    if not isinstance(p, (list, tuple)) or len(p) != 3:
        raise ValueError("xyz required")
    return tuple(map(_scalar, p))


def _box(p):
    if not isinstance(p, dict) or not {"lo", "hi", "radius"} <= p.keys():
        raise ValueError("incomplete support")
    lo, hi = _point(p["lo"]), _point(p["hi"])
    if any(a >= b for a, b in zip(lo, hi)):
        raise ValueError("empty support")
    scale = min(_scalar(p[k]) for k in ("radius", "curvature_radius", "length") if k in p)
    if scale <= 0:
        raise ValueError("invalid local scale")
    # C6 pads every world axis by max station semiaxis on both sides.
    # Thus A >= major and b <= minor over the entire tapered segment.
    # Evaluate b²/A exactly once per primitive, round down to binary64.
    A = min(Fraction(y)-Fraction(x) for x,y in zip(lo,hi))/2
    b = Fraction(p["radius"])
    if A > b:
        rho = b*b/A
        rounded = float(rho)
        scale = min(scale, nextafter(rounded, 0.) if rounded > rho else rounded)
    return lo, hi, scale, _axis(p)


def _axis(p):
    # Frozen C6 c4d85e08 layout. Fail closed on incompatible sweeps.
    data = p.get("_data")
    if data is None and "owner" not in p:
        return None  # R4 analytic box fixtures without a sweep
    if not isinstance(data, tuple) or len(data) != 11:
        raise ValueError("missing axial support")
    a, b, t = map(_point, data[:3])
    length = _scalar(data[8])
    if length <= 0 or length != dist(a,b) or not any(t):
        raise ValueError("invalid axial support")
    mid = tuple(float((Fraction(x)+Fraction(y))/2) for x,y in zip(a,b))
    return a, b, t, length, mid


def _beyond(left, right, base, direction, sign):
    # Upper bound on signed axial projection towards the segment.
    upper = 0.
    for low, high, origin, v in zip(left, right, base, direction):
        v *= sign
        if v:
            x = high if v > 0 else low
            delta = nextafter(x-origin, inf if v > 0 else -inf)
            upper = nextafter(upper+nextafter(delta*v, inf), inf)
    return upper < 0


def _axial(axis, left, right, size, values):
    a, b, t, length, mid = axis
    if size*4 > length:
        return not (_beyond(left,right,a,t,1) or _beyond(left,right,b,t,-1))
    # With h <= min(length,radius)/4 the whole midpoint cube fits
    # inside the segment (diagonal sqrt(3)*h < min(length/2,radius)).
    # Hard minimum cannot turn an interior sample positive.
    if all(l <= m <= r for l,m,r in zip(left,mid,right)) and min(values) >= 0:
        raise ValueError("unresolved axial midpoint")
    return False


def _index(rows):
    # All internal boxes enclose the complete union of descendant boxes.
    if len(rows) == 1:
        return (*rows[0], ())
    lo = tuple(map(min, zip(*(r[0] for r in rows))))
    hi = tuple(map(max, zip(*(r[1] for r in rows))))
    axis = max(range(3), key=lambda i: hi[i]-lo[i])
    rows.sort(key=lambda r: r[0][axis]*.5+r[1][axis]*.5)
    k = len(rows)//2
    return lo, hi, None, None, (_index(rows[:k]), _index(rows[k:]))


def prepare(primitives, config):
    """Compile immutable bounds. Only disjoint support permits skip."""
    if not isinstance(config, dict) or _scalar(config.get("samples_per_radius")) != 4:
        raise ValueError("expected R4 sampling rate")
    if not isinstance(primitives, (list, tuple)) or not primitives:
        raise ValueError("missing supports")
    root = _index(list(map(_box, primitives)))

    # C1 evaluates o + step*(i + h/2) and the corners separately.
    # Cover the multiplication and addition at both locations, even
    # when cancellation near the origin magnifies their relative error.
    pad = 0.
    if "origin" in config:
        origin = _point(config["origin"])
        depth = config.get("depth")
        if type(depth) is not int or not 0 <= depth <= 52:
            raise ValueError("invalid depth")
        span = _scalar(config.get("step"))*(1 << depth)
        if not isfinite(span) or span <= 0:
            raise ValueError("invalid span")
        pad = 4*ulp(_scalar(max(map(abs, origin))+span))

    def decide(center, size, values):
        c = _point(center)
        if _scalar(size) <= 0 or not isinstance(values, (list, tuple)) or len(values) != 8:
            raise ValueError("invalid cube")
        for value in values:
            _scalar(value)
        half = nextafter(size*.5+pad, inf)
        left = tuple(nextafter(x-half, -inf) for x in c)
        right = tuple(nextafter(x+half, inf) for x in c)
        pending = [root]
        supported = False
        while pending:
            lo, hi, scale, axis, children = pending.pop()
            if (right[0] < lo[0] or left[0] > hi[0] or
                    right[1] < lo[1] or left[1] > hi[1] or
                    right[2] < lo[2] or left[2] > hi[2]):
                continue
            if children:
                pending.extend(children)
            elif size*4 > scale or (axis and _axial(axis,left,right,size,values)):
                return "split"
            else:
                supported = True
        if supported:
            return "leaf"
        if min(values) <= 0:
            raise ValueError("field contradicts support")
        return "skip"

    return decide
