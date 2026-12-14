"""C9 local contact diagnostic. Never changes the C7 sample used by extraction.
GPU-TWIN: exempt — optional offline authoring check from a fixed plan.
"""
from math import atan2, degrees, dist, hypot, isfinite
from .. import sections


def _xyz(p):
    if (not isinstance(p, (list, tuple)) or len(p) != 3 or
            not all(type(v) in (float, int) and isfinite(v) for v in p)):
        raise ValueError("invalid point")
    return tuple(p)


def _sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def _dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def _cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def _rise(t):
    t = min(1., max(0., t))
    return t*t*(3-2*t)


class _Contact:
    def __init__(self, plan, prim, sample, pair, witness, probes, distance):
        sections.validate(plan)
        parts = {p["id"]: p for p in plan["parts"]}
        a, b = pair
        if a == b or a not in parts or b not in parts or parts[b]["parent"] != a:
            raise ValueError("no parent-child relation")
        self.pair = (a, b)
        self.w = _xyz(witness)
        self.sample, self.distance = sample, distance
        self.prim = tuple(prim)
        from collections import Counter
        if Counter(s["owner"] for s in self.prim) != {
                name: len(part["points"])-1 for name,part in parts.items()}:
            raise ValueError("incomplete fields")
        scales = [s["radius"] for s in self.prim if s["owner"] in pair]
        if not all(isfinite(x) and x > 0 for x in scales):
            raise ValueError("invalid radius")
        self.k = k = min(scales)/16
        if k <= 0:
            raise ValueError("invalid scale")
        self.planes = []
        for name in pair:
            part = parts[name]
            basis = sections.frames(part)
            for i in range(len(basis)-1):
                for f in (0., .25, .5, .75, 1.):
                    p, _, frame = sections.sample(part, i, f, basis)
                    self.planes.append((p, frame[2]))
        x, y, other = self._values(self.w)
        if x != 0 or y != 0 or other <= k:
            raise ValueError("no exposed crossing")
        if len(probes) != 4:
            raise ValueError("missing contact evidence")
        for p, signs in zip(probes, ((-1,-1),(1,1),(-1,1),(1,-1))):
            p = _xyz(p)
            x, y, other = self._values(p)
            if (dist(p, self.w) > k or x*signs[0] <= 0 or
                    y*signs[1] <= 0 or other <= k):
                raise ValueError("ambiguous contact")

    def __call__(self, p):
        return self.sample(_xyz(p))

    def _values(self, p):
        best = {}
        for record in self.prim:
            name = record["owner"]
            v = self.distance(record, p)
            if not isfinite(v):
                raise ValueError("invalid proxy")
            best[name] = min(v, best.get(name, v))
        value, owner = self(p)
        if (owner not in self.pair or value != best[owner] or
                value != min(best.values()) or not isfinite(value)):
            raise ValueError("foreign or inconsistent field")
        x, y = (best.pop(name) for name in self.pair)
        other = min(best.values(), default=float("inf"))
        return x, y, other

    def proposal(self, p):
        p = _xyz(p)
        value, owner = self(p)
        k = self.k
        mask = _rise(4-dist(p, self.w)/k)*_rise(2-abs(value)/k)
        if not mask or owner not in self.pair:
            return value, owner
        for origin, normal in self.planes:
            mask *= _rise(abs(_dot(_sub(p, origin), normal))/k-1)
            if not mask:
                return value, owner
        a, b, other = self._values(p)
        mask *= _rise((other-value)/k-1)
        gap = abs(a-b)
        if gap >= k or not mask:
            return value, owner
        # min = (a+b-gap)/2. At full support cancel its linear cusp.
        # Nonnegative, peak 2k/27. Cannot turn exterior into interior.
        candidate = value + .5*gap*(1-gap/k)**2*mask
        if not 0 <= candidate-value <= k/4:
            raise ValueError("field bound")
        return candidate, owner

    def hits(self, inside, outside):
        a, b = _xyz(inside), _xyz(outside)
        if max(dist(a, self.w), dist(b, self.w)) > 4*self.k:
            raise ValueError("nonlocal bracket")

        def root(fn):
            lo, hi = a, b
            if not fn(lo)[0] < 0 < fn(hi)[0]:
                raise ValueError("missing directed bracket")
            for _ in range(56):
                mid = tuple(x*.5+y*.5 for x, y in zip(lo, hi))
                if fn(mid)[0] < 0:
                    lo = mid
                else:
                    hi = mid
            if abs(fn(hi)[0]) > 1e-12:
                raise ValueError("unresolved hit")
            return hi

        initial, trial = root(self), root(self.proposal)
        if dist(initial, trial) > self.k/2 or dist(a, trial) > dist(a, initial):
            raise ValueError("surface displacement")
        return initial, trial


def prepare(plan, primitives, sample, pair, witness, probes, distance):
    try:
        return _Contact(plan, primitives, sample, pair, witness, probes, distance)
    except (KeyError, TypeError, IndexError, OverflowError) as exc:
        raise ValueError("invalid contact input") from exc


def angles(positions, indices):
    """Oriented open test strips. Boundary edges do not contribute."""
    xyz = [_xyz(p) for p in positions]
    if not indices or len(indices)%3 or any(
            type(i) is not int or not 0 <= i < len(xyz) for i in indices):
        raise ValueError("indices")
    edges = {}
    turns, curvature = [], []
    for i in range(0, len(indices), 3):
        tri = indices[i:i+3]
        a, b, c = (xyz[x] for x in tri)
        n = _cross(_sub(b, a), _sub(c, a))
        size = hypot(*n)
        if not size or not isfinite(size):
            raise ValueError("degenerate face")
        n = tuple(t/size for t in n)
        for j, x in enumerate(tri):
            y = tri[j-1]
            key = min(x,y), max(x,y)
            # Dual span is the mean face altitude normal to the hinge.
            h = size/dist(xyz[x],xyz[y])
            if key not in edges:
                edges[key] = (x, n, h)
                continue
            if not edges[key] or edges[key][0] == x:
                raise ValueError("invalid incidence")
            _, prev, height = edges[key]
            edges[key] = None
            theta = atan2(hypot(*_cross(prev,n)), _dot(prev,n))
            turns.append(degrees(theta))
            curvature.append(2*theta/(h+height))
    if not turns:
        raise ValueError("no hinge")
    turns.sort()
    return dict(edges=len(turns), max_deg=turns[-1], p95_deg=turns[(19*len(turns)-1)//20],
                above_30=sum(t > 30 for t in turns), peak_turn_per_m=max(curvature))
