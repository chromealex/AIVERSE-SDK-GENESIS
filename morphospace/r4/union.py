"""R4 exact minimum of C6 signed proxies on the immutable authoring plan.
GPU-TWIN: exempt — offline asset preparation, no runtime simulation state.
"""
from math import isfinite


def _finite(x):
    try:
        return type(x) in (float, int) and isfinite(x)
    except OverflowError:
        return False


def _point(p):
    if not isinstance(p, (list, tuple)) or len(p) != 3 or not all(map(_finite, p)):
        raise ValueError("invalid union point")
    return tuple(p)


def _tree(rows):
    lo = tuple(min(row[0][i] for row in rows) for i in range(3))
    hi = tuple(max(row[1][i] for row in rows) for i in range(3))
    if len(rows) <= 4:
        return (lo, hi, tuple(rows), None)
    axis = max(range(3), key=lambda i: hi[i]-lo[i])
    rows.sort(key=lambda r: r[0][axis]*.5+r[1][axis]*.5)
    half = len(rows)//2
    return (lo, hi, None, (_tree(rows[:half]), _tree(rows[half:])))


def _gap(row, p):
    # Only strictly exterior points have an AABB lower bound. Inside,
    # even a zero lower bound would wrongly discard negative competitors.
    lo, hi = row[0], row[1]
    x, y, z = p
    return max(lo[0]-x, x-hi[0], lo[1]-y, y-hi[1], lo[2]-z, z-hi[2])


class _Union:
    def __init__(self, primitives, distance):
        rows = []
        if not isinstance(primitives, (list, tuple)) or not primitives:
            raise ValueError("empty union")
        for index, prim in enumerate(primitives):
            if not isinstance(prim, dict):
                raise ValueError("invalid primitive")
            owner, radius = prim.get("owner"), prim.get("radius")
            if not isinstance(owner, str) or not owner or not _finite(radius) or radius <= 0:
                raise ValueError("invalid primitive owner or scale")
            lo, hi = _point(prim.get("lo")), _point(prim.get("hi"))
            if any(a > b for a,b in zip(lo,hi)):
                raise ValueError("inverted primitive bounds")
            rows.append((lo, hi, index, owner, prim))
        self._rows = tuple(rows)
        self._root = _tree(rows)
        self._distance = distance

    def _value(self, row, p):
        value = self._distance(row[4], p)
        if not _finite(value):
            raise ValueError("nonfinite primitive value")
        return float(value), row[2], row[3]

    def __call__(self, point):
        """Scalar and owner. Equal values resolve by original primitive order."""
        p = _point(point)
        best = (float("inf"), len(self._rows), None)
        stack = [(self._root, 0.)]
        while stack:
            node, gap = stack.pop()
            if gap > 0 and gap > best[0]:
                continue
            if node[2] is not None:
                for row in node[2]:
                    gap = _gap(row,p)
                    if gap > 0 and gap > best[0]:
                        continue
                    candidate = self._value(row,p)
                    if candidate < best:
                        best = candidate
            else:
                a,b = node[3]
                ga,gb = _gap(a,p),_gap(b,p)
                if ga < gb:
                    stack.extend(((b,gb),(a,ga)))
                else:
                    stack.extend(((a,ga),(b,gb)))
        return best[0], best[2]

    def witness(self, point):
        """Full scan for diagnostics. Compare distinct owners, not segments."""
        p = _point(point)
        by_owner = {}
        for row in self._rows:
            candidate = self._value(row,p)
            owner = candidate[2]
            if owner not in by_owner or candidate < by_owner[owner]:
                by_owner[owner] = candidate
        ordered = sorted(by_owner.values())
        value, index, owner = ordered[0]
        margin = ordered[1][0]-value if len(ordered)>1 else None
        return value, owner, index, margin


    def require_contact(self, owners):
        """Require a C12 interior witness, never sufficient for an exterior seam."""
        from . import contacts
        classify = contacts.prepare([row[4] for row in self._rows], self._distance)
        return _overlap(classify, owners)

    def protect(self, plan, pair, witness, probes):
        """C9 diagnostic only. This never changes the union or its attribution."""
        from . import blend
        self.require_contact(pair)
        return blend.prepare(plan, [row[4] for row in self._rows], self, pair,
                             witness, probes, self._distance)


def _overlap(classify, owners):
    result = classify(owners)
    if result["kind"] != "overlap":
        raise ValueError("contact "+result["kind"])
    return result


def checked(plan, primitives):
    """C23 plan-level gate. Refuse gaps and unconfirmed required contacts.

    Only explicit parent-child relations are mandatory. Multiple roots need
    a connected overlap graph, not simultaneous pairwise common interiors.
    The C18 exterior and connectivity checks are still required.
    """
    from . import contacts
    sample = prepare(primitives)
    if not isinstance(plan, dict) or not isinstance(plan.get("parts"), list):
        raise ValueError("invalid contact plan")
    expected = []
    roots, edges, known = [], [], set()
    for part in plan["parts"]:
        if not isinstance(part, dict):
            raise ValueError("invalid contact record")
        key, parent, points = part.get("id"), part.get("parent"), part.get("points")
        if (not isinstance(key, str) or not key or key in known or
                not isinstance(points, list) or len(points)<2):
            raise ValueError("invalid contact owner")
        if parent is None:
            roots.append(key)
        elif not isinstance(parent, str) or parent not in known:
            raise ValueError("invalid contact parent")
        else:
            edges.append((parent,key))
        expected.extend([key]*(len(points)-1))
        known.add(key)
    if [row[3] for row in sample._rows] != expected:
        raise ValueError("incomplete contact roster")
    classify = contacts.prepare(primitives, sample._distance)
    for pair in edges:
        _overlap(classify, pair)
    reached = {roots[0]}
    while len(reached)<len(roots):
        before = len(reached)
        unknown = False
        for a in roots:
            if a in reached:
                for b in roots:
                    if b in reached:
                        continue
                    kind = classify((a,b))["kind"]
                    if kind=="overlap":
                        reached.add(b)
                    elif kind=="unknown":
                        unknown = True
        if before==len(reached):
            raise ValueError("contact unknown" if unknown else "contact gap")
    return sample


def prepare(primitives):
    """C23 sampling API. C6 supplies the exterior box bound (f697b01a)."""
    from . import field
    return _Union(primitives, field.distance)
