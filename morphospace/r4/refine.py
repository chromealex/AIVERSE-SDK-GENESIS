"""Conservative support refinement in metres for the offline R4 path.
GPU-TWIN: exempt — asset authoring only, outside engine simulation.
"""
from math import inf, isfinite, nextafter, ulp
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
    return lo, hi, scale


def _index(rows):
    # All internal boxes enclose the complete union of descendant boxes.
    if len(rows) == 1:
        return (*rows[0], ())
    lo = tuple(map(min, zip(*(r[0] for r in rows))))
    hi = tuple(map(max, zip(*(r[1] for r in rows))))
    axis = max(range(3), key=lambda i: hi[i]-lo[i])
    rows.sort(key=lambda r: r[0][axis]*.5+r[1][axis]*.5)
    k = len(rows)//2
    return lo, hi, None, (_index(rows[:k]), _index(rows[k:]))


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
            lo, hi, scale, children = pending.pop()
            if (right[0] < lo[0] or left[0] > hi[0] or
                    right[1] < lo[1] or left[1] > hi[1] or
                    right[2] < lo[2] or left[2] > hi[2]):
                continue
            if children:
                pending.extend(children)
            elif size*4 > scale:
                return "split"
            else:
                supported = True
        if supported:
            return "leaf"
        if min(values) <= 0:
            raise ValueError("field contradicts support")
        return "skip"

    return decide
