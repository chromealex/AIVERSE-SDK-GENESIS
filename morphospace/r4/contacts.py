"""Conservative source-volume witnesses. Never a surface or seam test.
GPU-TWIN: exempt — offline diagnostic of immutable authoring inputs.
"""
from fractions import Fraction
from itertools import product
from math import isfinite, nextafter
from itertools import islice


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


def _axis(records, indices):
    if len(indices) != 2 or any("_data" not in records[i] for i in indices):
        return
    segments = [records[i]["_data"][:2] for i in indices]
    fractions = [.5, .25, .75]
    for k in range(3, 17):
        fractions.extend((2.**-k, 1.-2.**-k))
    for f in fractions:
        for j, (a, b) in enumerate(segments):
            p = tuple((1-f)*x + f*y for x,y in zip(a,b))
            yield p
            c,d = segments[1-j]
            v = tuple(y-x for x,y in zip(c,d))
            scale = max(map(abs,v))
            if not scale:
                continue
            unit = tuple(x/scale for x in v)
            h = sum((x-y)*t for x,y,t in zip(p,c,unit))
            u = min(1., max(0., h/scale/sum(t*t for t in unit)))
            q = tuple((1-u)*x + u*y for x,y in zip(c,d))
            yield tuple(x*.5+y*.5 for x,y in zip(p,q))


def _centres(lo, hi):
    # Morton order within each level, without allocating an octree.
    for depth in range(9):
        n = 1 << depth
        axes = [tuple(float(((2*n-2*i-1)*Fraction(x)+(2*i+1)*Fraction(y))/(2*n))
                      for i in range(n)) for x,y in zip(lo,hi)]
        for code in range(n**3):
            yield tuple(axis[sum(((code >> (3*i+j)) & 1) << i for i in range(depth))]
                        for j,axis in enumerate(axes))


def _extra(records, groups):
    from collections import deque
    for axis in (True, False):
        queue = deque()
        for ids, lo, hi in _boxes(groups):
            if not all(nextafter(x,y) < y for x,y in zip(lo,hi)):
                continue
            candidates = _axis(records,ids) if axis else _centres(lo,hi)
            item = (ids,lo,hi,candidates)
            for p in candidates:
                if all(x < t < y for x,t,y in zip(lo,p,hi)):
                    yield ids,p
                    queue.append(item)
                    break
        while queue:
            item = ids,lo,hi,candidates = queue.popleft()
            for p in candidates:
                if all(x < t < y for x,t,y in zip(lo,p,hi)):
                    yield ids,p
                    queue.append(item)
                    break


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

    # Frozen R4 provides the signed proxy only. Honour C6's stronger
    # interval guard when the owner supplies it in the field module.
    guard = None
    if any("_data" in r for r in records):
        from . import field
        if distance is field.distance:
            guard = getattr(field, "interior", None)

    def proof(indices, point):
        values = tuple(_number(distance(records[i],point)) for i in indices)
        if max(values) < 0 and (guard is None or all(guard(records[i],point) for i in indices)):
            return dict(kind="overlap", point=point, indices=indices, values=values)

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
                result = proof(indices,point)
                if result:
                    return result
        if found:
            choices = [groups[k] for k in owners]
            for indices, point in islice(_extra(records,choices),4096):
                result = proof(indices,point)
                if result:
                    return result
        return dict(kind="unknown" if found else "gap", point=None, indices=None, values=None)

    return classify
