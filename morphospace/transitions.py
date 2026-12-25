"""Schema-driven, reversible paths. Only traits enter the construction."""
import math
from . import traits


def _path(a, b):
    a, b = traits.validate(a), traits.validate(b)
    reverse = traits.canonical(b) < traits.canonical(a)
    if reverse:
        a, b = b, a
    # Slots use the owner's order. Grow or retract unmatched distal slots
    # from their own anchor, without changing indices of surviving slots.
    for src, dst in ((a, b), (b, a)):
        for slot in src["appendages"][len(dst["appendages"]):]:
            small = dict(slot)
            for key in ("length", "width", "depth"):
                small[key] = traits.APPENDAGE["properties"][key]["minimum"]
            dst["appendages"].append(small)
    return a, b, reverse


def _walk(rule, a, b, t, events):
    kind = rule["type"]
    if kind == "object":
        return {k: _walk(v, a[k], b[k], t, events)
                for k, v in rule["properties"].items()}
    if kind == "array":
        return [_walk(rule["items"], x, y, t, events) for x, y in zip(a, b)]
    if a == b:
        return a
    if kind == "number":
        # Convex segment, including signed bend angles (not periodic phases).
        return min(max(a, b), max(min(a, b), a + (b - a) * t))
    if kind == "integer":
        distance = abs(b - a)
        if events is not None:
            events.update(round((j + .5) / distance, 14) for j in range(distance))
        steps = math.floor(round(distance * t, 11) + .5)
        return a + (steps if b > a else -steps)
    if events is not None:
        events.add(.5)
    return a if t < .5 else b


def interpolate(a, b, t):
    """Return a detached canonical snapshot, with no asset or seed lookup."""
    if type(t) not in (float, int) or not 0 <= t <= 1:
        raise ValueError("invalid interpolation parameter")
    if t in (0, 1):
        traits.validate(b if t == 0 else a)
        return traits.validate(a if t == 0 else b)
    left, right, reverse = _path(a, b)
    u = round(1 - t if reverse else t, 14)
    return traits.validate(_walk(traits.SCHEMA, left, right, u, None))


def events(a, b):
    """Discrete trait crossings and endpoint changes of active owners/slots."""
    left, right, reverse = _path(a, b)
    points = set()
    _walk(traits.SCHEMA, left, right, 0, points)
    result = {round(1 - p, 14) if reverse else p for p in points}
    a, b = traits.validate(a), traits.validate(b)
    for t, x, y in ((0., a, b), (1., b, a)):
        if (len(x["appendages"]) < len(y["appendages"])
                or any(x[k] == 0 < y[k] for k in ("head", "neck", "tail", "sensorSize"))
                or (x["plant"] in (0, 1) and x["plant"] != y["plant"])):
            result.add(t)
    return sorted(result)


def samples(a, b):
    """Unique ordered samples including each crossing and its neighbourhood."""
    points = {0., .25, .5, .75, 1.}
    for t in events(a, b):
        points.update(round(t + d, 14) for d in (-1e-6, 0., 1e-6) if 0 <= t + d <= 1)
    return sorted(points)


def admissions(a, b, seed, make_plan, preflight):
    """Report one result per sample, delegating all admission rules to C17.

    A successful preflight only admits a plan to meshing. It says nothing
    about surface, material or GLB validity. Unexpected failures propagate.
    """
    traits.validate_seed(seed)
    for t in samples(a, b):
        stage = "interpolation"
        try:
            vector = interpolate(a, b, t)
            stage = "plan"
            plan = make_plan(vector, seed)
            stage = "preflight"
            preflight(plan)
        except ValueError as exc:
            yield dict(t=t, seed=seed, stage=stage, admitted=False, reason=str(exc))
        else:
            yield dict(t=t, seed=seed, stage=stage, admitted=True)


def samples_v2(a, b, seed=42):
    """Union of the legacy grid and E1 changes with their one-sided guards."""
    from .events import prepare
    return prepare(a, b, seed).samples()


def interpolate_v2(a, b, t, seed=42):
    """Return vector, seed, active plan and semantic sidecar from one endpoint pair."""
    from .events import prepare
    return prepare(a, b, seed).at(t)
