"""One C2 request round over one local liquid stock. See C2.md."""
from math import expm1, fsum, isfinite
import re

TRACE = "Mo Ni Co Zn Cu Mn Mg Ca Se W".split()
SOURCE = {x: x + ".aq" for x in ["P", "Si", *TRACE]}
SOURCE.update(N="N.nh4", S="S.sulfate", Fe="Fe.II")


def example():
    return {
        "cohorts": {
            "a": dict(quota={"P": .01, "N": .1}, growthMolCyr=.001,
                      energyJyr=10., costJmolC=20000., mortalityYr=.2),
            "b": dict(quota={"P": .02, "Si": .05}, growthMolCyr=.001,
                      energyJyr=20., costJmolC=20000., mortalityYr=.1),
        },
        "decayYr": .5, "burialYr": .1, "accessible": {},
    }


def _amount(x):
    if type(x) not in (int, float) or not isfinite(x) or x < 0:
        raise ValueError("Invalid C2 budget")
    return x


def pools(cfg):
    """Only new empty labels. On reconfiguration, use setdefault to extend."""
    labels = {}
    for cid, row in cfg.get("cohorts", {}).items():
        if not isinstance(cid, str) or not re.fullmatch(r"[A-Za-z0-9_-]+", cid):
            raise ValueError("Invalid cohort ID")
        q = row["quota"]
        if not q or not all(e in SOURCE and _amount(v) > 0 for e, v in q.items()):
            raise ValueError("Expected positive, explicit nutrient quotas")
        for e in q:
            for tag in ("bio_" + cid, "detritus", "burial"):
                labels[e + "." + tag] = 0.
    return labels


def _allocate(request, quotas, budget):
    # Raise all active fractions of potential growth together. Freeze consumers
    # of each exhausted resource, then redistribute the remaining capacity.
    grants = dict.fromkeys(request, 0.)
    active = [cid for cid, x in request.items() if x]
    left = 1.
    while active and left > 0:
        demand = {e: fsum(request[c] * quotas[c].get(e, 0.) for c in active)
                  for e in budget}
        if not all(isfinite(x) for x in demand.values()) or not any(demand.values()):
            raise ValueError("Unrepresentable C2 demand")
        fraction, limiting = min((budget[e] / x, e) for e, x in demand.items() if x)
        delta = min(left, fraction)
        for cid in active:
            grants[cid] += request[cid] * delta
        for e, x in demand.items():
            budget[e] = max(0., budget[e] - x * delta)
        active = [c for c in active if limiting not in quotas[c]]
        left -= delta
    return grants


def step(box, env, dt, cfg, move):
    """Return granted mol C by cohort. C2 is the sole carbon and energy owner."""
    rows = cfg["cohorts"]
    quotas = {cid: rows[cid]["quota"] for cid in sorted(rows)}
    required = pools(cfg)
    if not required.keys() <= box.keys():
        raise ValueError("Initialize C2 labels before stepping")
    _amount(dt)
    decay, burial = _amount(cfg["decayYr"]), _amount(cfg["burialYr"])
    turnover = _amount(decay + burial)
    access = cfg.get("accessible", {})
    if any(e not in SOURCE or _amount(a) > 1 for e, a in access.items()):
        raise ValueError("Invalid accessible fraction")
    request = {}
    for cid in quotas:
        c = rows[cid]
        _amount(c["mortalityYr"])
        if not _amount(c["costJmolC"]):
            raise ValueError("Expected positive growth cost")
        rate = min(_amount(c["growthMolCyr"]), _amount(c["energyJyr"]) / c["costJmolC"])
        request[cid] = _amount(rate * dt)

    budget = {}
    for e in sorted({e for q in quotas.values() for e in q}):
        if e in TRACE and e not in access:
            raise ValueError("Unknown trace availability")
        budget[e] = _amount(box.get(SOURCE[e])) * access.get(e, 1.)
    for k in required:
        _amount(box[k])
    if not _amount(env["kg"]) or not dt:
        return dict.fromkeys(request, 0.)
    grants = _allocate(request, quotas, budget)

    # Old detritus is processed before deaths. New releases cannot fund this round.
    for e, src in SOURCE.items():
        det = e + ".detritus"
        if box.get(det, 0.) and turnover:
            loss = box[det] * -expm1(-turnover * dt)
            release = loss * (decay / turnover)
            if release:
                move(det, src, release)
            if loss > release:
                move(det, e + ".burial", min(box[det], loss - release))
        for cid, q in quotas.items():
            bio = e + ".bio_" + cid
            if box.get(bio, 0.):
                dead = box[bio] * -expm1(-rows[cid]["mortalityYr"] * dt)
                if dead:
                    move(bio, det, dead)
            uptake = grants[cid] * q.get(e, 0.)
            if uptake:
                move(src, bio, min(box[src], uptake))
    return grants
