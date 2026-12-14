"""Conservative source-volume witnesses. Never a surface or seam test.
GPU-TWIN: exempt — offline diagnostic of immutable authoring inputs.
"""
from hashlib import sha256
from json import dumps
from collections import deque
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

    from . import field
    if distance is not field.distance or not all("_data" in r for r in records):
        raise ValueError("certification requires C6 primitives and field")

    def classify(owners):
        if (not isinstance(owners, (tuple, list)) or len(owners)<2 or
                not all(isinstance(k,str) and k in groups for k in owners) or
                len(set(owners)) != len(owners)):
            raise ValueError("distinct known owners required")
        trace = sha256()

        def log(*event):
            trace.update((dumps(_encode(event),separators=(",",":"))+"\n").encode("ascii"))

        log("owners", owners)
        for i,r in enumerate(records):
            if r["owner"] in owners:
                log("source",i,r["owner"],r["lo"],r["hi"],r["radius"],r["_data"])
        queue = deque()
        nodes = depth = 0

        def finish(kind,reason,indices=None,point=None,values=None):
            log("end",kind,reason,nodes,depth,len(queue))
            proof = dict(reason=reason,nodes=nodes,depth=depth,sha256=trace.hexdigest())
            return dict(kind=kind,indices=indices,point=point,values=values,proof=proof)

        def probe(ids,p,stage=None):
            values = tuple(_number(distance(records[i],p)) for i in ids)
            ok = max(values)<0 and all(field.interior(records[i],p) for i in ids)
            if stage:
                log(stage,ids,p,values,ok)
            return values if ok else None

        choices = [groups[k] for k in owners]
        found = False
        for ids,lo,hi in _boxes(choices):
            found = True
            if any(x == y for x,y in zip(lo,hi)):
                continue
            for p in product(*map(_probes,lo,hi)):
                if not all(x < t < y for x,t,y in zip(lo,p,hi)):
                    continue
                values = probe(ids,p,"scan")
                if values:
                    return finish("overlap","scan",ids,p,values)
        if not found:
            return finish("gap","supports")
        for ids,p in islice(_extra(records,choices),4096):
            values = probe(ids,p,"extra")
            if values:
                return finish("overlap","extra",ids,p,values)

        for ids,lo,hi in _boxes(choices):
            log("root",ids,lo,hi)
            queue.append((ids,lo,hi,0))
        unresolved = None
        tangent = False
        while queue and nodes < 16384:
            ids,lo,hi,d = queue.popleft()
            nodes += 1
            depth = max(depth,d)
            lower = tuple(field.bounds(records[i],lo,hi)[0] for i in ids)
            cell = ("cell",ids,d,lo,hi,lower)
            if any(v>0 for v in lower):
                log(*cell,"exclude",None)
                continue
            a,b = tuple(map(Fraction,lo)),tuple(map(Fraction,hi))
            p = tuple(float((x+y)/2) for x,y in zip(a,b))
            values = probe(ids,p)
            if values:
                log(*cell,"inside",(p,values))
                return finish("overlap","cell",ids,p,values)
            if not d and len(ids)==2:
                boundary = _tangent(*(records[i]["_data"] for i in ids))
                if boundary:
                    log(*cell,"tangent",boundary)
                    tangent = True
                    continue
            j = max(range(3),key=lambda i:b[i]-a[i])
            if d==48 or not lo[j]<p[j]<hi[j]:
                reason = "depth" if d==48 else "collapse"
                log(*cell,reason,None)
                unresolved = unresolved or reason
                continue
            log(*cell,"split",(j,p[j]))
            queue.append((ids,lo,hi[:j]+(p[j],)+hi[j+1:],d+1))
            queue.append((ids,lo[:j]+(p[j],)+lo[j+1:],hi,d+1))
        if queue or unresolved:
            return finish("unknown","budget" if queue else unresolved)
        return finish("tangent","exact") if tangent else finish("gap","cover")

    return classify


def _encode(value):
    if isinstance(value,(tuple,list)):
        return [_encode(v) for v in value]
    return value.hex() if isinstance(value,float) else value


def _cylinder(data):
    a,b,t,u,v,twist,r,s,_,left,right = data
    if twist or left is not None or right is not None or len(set((*r,*s)))!=1:
        return None
    axes = []
    for vector in (t,u,v):
        if sorted(map(abs,vector))!=[0,0,1]:
            return None
        axes.append(next(i for i,c in enumerate(vector) if c))
    j = axes[0]
    if (len(set(axes))!=3 or any(a[i]!=b[i] for i in axes[1:]) or
            (b[j]-a[j])*t[j]<=0):
        return None
    return j,tuple(map(Fraction,a)),Fraction(b[j]),Fraction(r[0])


def _tangent(first,second):
    # Closed disk products. Equality in the radial or axial constraint
    # excludes every joint interior point. The radius-weighted centre
    # lies in both disks and the shared height lies in both intervals.
    x,y = _cylinder(first),_cylinder(second)
    if not x or not y or x[0]!=y[0]:
        return None
    j,a,b,r = x
    _,c,d,s = y
    low = max(min(a[j],b),min(c[j],d))
    high = min(max(a[j],b),max(c[j],d))
    slack = (r+s)**2-sum((a[i]-c[i])**2 for i in range(3) if i!=j)
    if low>high or slack<0 or (low<high and slack>0):
        return None
    return tuple(str((low+high)/2 if i==j else (s*a[i]+r*c[i])/(r+s))
                 for i in range(3))


def verify(primitives,owners,record):
    """Replay from the immutable C6 input, including all excluded pairs."""
    expected = prepare(primitives)(owners)
    if isinstance(record,dict) and "owners" in record:
        expected["owners"] = tuple(owners)
    try:
        if dumps(record,sort_keys=True,allow_nan=False)==dumps(expected,sort_keys=True):
            return True
    except (TypeError,ValueError,OverflowError):
        pass
    raise ValueError("invalid contact certificate")
