"""Conservative source-volume witnesses. Never a surface or seam test.
GPU-TWIN: exempt — offline diagnostic of immutable authoring inputs.
"""
from fractions import Fraction
from itertools import product
from math import isfinite


def _number(x):
    if type(x) not in (int, float):
        raise ValueError("expected finite scalar")
    try:
        x = float(x)
    except OverflowError as error:
        raise ValueError("outside binary64") from error
    if not isfinite(x):
        raise ValueError("nonfinite scalar")
    return x


def _point(p):
    if not isinstance(p, (tuple, list)) or len(p) != 3:
        raise ValueError("invalid box point")
    return tuple(map(_number, p))


def _probes(lo, hi):
    # Round each exact dyadic combination once, even for adjacent floats.
    a, b = Fraction(lo), Fraction(hi)
    return tuple(dict.fromkeys(float(((4-i)*a+i*b)/4) for i in (2,1,3)))


def _boxes(groups):
    # Intersect closed supports incrementally. Never infer separation
    # from a missing negative sample or a non-Euclidean field value.
    stack = [((), None, None, iter(groups[0]))]
    while stack:
        ids, lo, hi, choices = stack[-1]
        entry = next(choices, None)
        if entry is None:
            stack.pop()
            continue
        i, a, b = entry
        lower = a if lo is None else tuple(map(max, lo, a))
        upper = b if hi is None else tuple(map(min, hi, b))
        if any(x > y for x,y in zip(lower, upper)):
            continue
        selected = ids + (i,)
        if len(selected) == len(groups):
            yield selected, lower, upper
        else:
            stack.append((selected, lower, upper, iter(groups[len(selected)])))


def prepare(primitives, distance=None):
    """Return classify(owners). The C6 primitive snapshot must stay immutable."""
    if not isinstance(primitives, (list, tuple)) or not primitives:
        raise ValueError("empty primitive snapshot")
    records = tuple(primitives)
    groups = {}
    for i, record in enumerate(records):
        if not isinstance(record, dict):
            raise ValueError("primitive record")
        owner = record.get("owner")
        if not isinstance(owner, str) or not owner:
            raise ValueError("owner id")
        lo, hi = _point(record.get("lo")), _point(record.get("hi"))
        if any(a > b for a,b in zip(lo,hi)) or _number(record.get("radius")) <= 0:
            raise ValueError("invalid support")
        groups.setdefault(owner, []).append((i,lo,hi))
    if distance is None:
        from .field import distance
    if not callable(distance):
        raise ValueError("distance function")

    def classify(owners):
        if (not isinstance(owners, (tuple, list)) or len(owners)<2 or
                not all(isinstance(k,str) and k in groups for k in owners) or
                len(set(owners)) != len(owners)):
            raise ValueError("distinct known owners required")
        found = False
        for indices, lo, hi in _boxes([groups[k] for k in owners]):
            found = True
            if any(x == y for x,y in zip(lo,hi)):
                continue
            for point in product(*map(_probes,lo,hi)):
                # A continuous strictly negative region cannot lie on its
                # conservative box boundary. Do not rely on roundoff there.
                if not all(x < p < y for x,p,y in zip(lo,point,hi)):
                    continue
                values = tuple(_number(distance(records[i],point)) for i in indices)
                if max(values)<0:
                    return dict(kind="overlap", point=point, indices=indices, values=values)
        return dict(kind="unknown" if found else "gap", point=None, indices=None, values=None)

    return classify
