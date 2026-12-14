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
        return _overlap(_proof(self, classify, owners))

    def protect(self, plan, pair, witness, probes):
        """C9 diagnostic only. This never changes the union or its attribution."""
        from . import blend
        self.require_contact(pair)
        return blend.prepare(plan, [row[4] for row in self._rows], self, pair,
                             witness, probes, self._distance)


def _certificate(sample, owners, result):
    """Check transcript structure, then ask C12 for exact search replay."""
    from . import contacts
    proof = result.get("proof")
    if (not isinstance(proof, dict) or
            not isinstance(proof.get("reason"), str) or not proof["reason"].strip() or
            type(proof.get("nodes")) is not int or not 0 <= proof["nodes"] <= 16384 or
            type(proof.get("depth")) is not int or not 0 <= proof["depth"] <= 48 or
            not isinstance(proof.get("sha256"), str) or len(proof["sha256"]) != 64 or
            not all(c in "0123456789abcdef" for c in proof["sha256"]) or
            ("owners" in result and tuple(result["owners"]) != owners)):
        raise ValueError("invalid contact transcript")
    verify = getattr(contacts, "verify", None)
    if not callable(verify) or verify([r[4] for r in sample._rows], owners, result) is not True:
        raise ValueError("unverified contact transcript")


def _inside(primitive, point, value):
    """Require a finite, strictly negative outward enclosure from C6."""
    from . import field
    if not callable(getattr(field, "witness", None)):
        raise ValueError("missing field verifier")
    witness = field.witness(primitive, point)
    if (not isinstance(witness, dict) or witness.get("kind") != "inside" or
            not all(_finite(witness.get(k)) for k in ("value","lower","upper","margin")) or
            not witness["lower"] <= witness["value"] == value <= witness["upper"] < 0 or
            witness["margin"] != -witness["upper"]):
        raise ValueError("uncertified contact sign")


def _proof(sample, classify, owners):
    """Validate C12 output against the exact named C6 primitive records."""
    owners = tuple(owners)
    result = classify(owners)
    fields = ("indices", "point", "values")
    if not isinstance(result, dict) or not all(k in result for k in fields):
        raise ValueError("incomplete contact evidence")
    kind = result.get("kind")
    _certificate(sample, owners, result)
    if kind in ("gap", "tangent", "unknown"):
        if any(result[k] is not None for k in fields):
            raise ValueError("unexpected contact witness")
        return dict(result, owners=owners)
    if kind != "overlap":
        raise ValueError("invalid contact class")
    point = _point(result["point"])
    indices, values = result["indices"], result["values"]
    if not all(isinstance(v, (list, tuple)) and len(v) == len(owners)
               for v in (indices, values)):
        raise ValueError("invalid witness length")
    for owner, i, value in zip(owners, indices, values):
        if type(i) is not int or not 0 <= i < len(sample._rows):
            raise ValueError("invalid witness index")
        row = sample._rows[i]
        if (row[3] != owner or not _finite(value) or value >= 0 or
                not all(a < x < b for a,x,b in zip(row[0],point,row[1])) or
                sample._value(row, point)[0] != value):
            raise ValueError("invalid contact witness")
        _inside(row[4], point, value)
    return dict(result, owners=owners, point=point, indices=tuple(indices),
                values=tuple(values))


def _overlap(result):
    if result["kind"] != "overlap":
        raise ValueError("contact "+result["kind"])
    return result


def _audit(plan, primitives):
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
    def record(pair):
        try:
            return _proof(sample, classify, pair)
        except (ValueError, KeyError, TypeError, IndexError, ArithmeticError):
            # A corrupt record is not a geometric classification. Do not copy
            # untrusted values or exception text into the diagnostic stream.
            return dict(owners=pair, kind="invalid", proof=None,
                        point=None, indices=None, values=None)

    records = tuple(record(pair) for pair in edges)
    return sample, records, roots, classify


def diagnose(plan, primitives):
    """All direct edges, in plan order. This does not authorize extraction."""
    return _audit(plan, primitives)[1]


def checked(plan, primitives, *, report=None):
    """Retain the first refusal while making the entire parent audit available."""
    sample, records, roots, classify = _audit(plan, primitives)
    if report is not None:
        report.extend(records)
    for result in records:
        _overlap(result)
    sample.contacts = records
    reached = {roots[0]}
    while len(reached)<len(roots):
        before = len(reached)
        blocked = set()
        for a in roots:
            if a in reached:
                for b in roots:
                    if b in reached:
                        continue
                    kind = _proof(sample, classify, (a,b))["kind"]
                    if kind=="overlap":
                        reached.add(b)
                    else:
                        blocked.add(kind)
        if before==len(reached):
            for kind in ("unknown", "tangent", "gap"):
                if kind in blocked:
                    raise ValueError("contact "+kind)
            raise ValueError("contact invalid")
    return sample


def prepare(primitives):
    """C23 sampling API. C6 supplies the exterior box bound (f697b01a)."""
    from . import field
    return _Union(primitives, field.distance)
