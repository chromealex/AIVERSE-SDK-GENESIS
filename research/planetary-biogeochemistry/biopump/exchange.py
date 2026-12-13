"""One private column and C2's real solver for E, no dissolved-water movement."""
from dataclasses import dataclass, replace
from math import expm1, fsum, isfinite
import json
from pathlib import Path
import sys

# C2's frozen living.py imports competition.allocate at top level.
ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT/"c2_snapshot"))
try:
    import living as c2
    from competition import allocate
finally:
    sys.path.pop(0)
if any(ROOT/"c2_snapshot" not in Path(m.__file__).resolve().parents for m in (c2, allocate)):
    raise ImportError("A different C2 implementation is already loaded")
from .pump import YEAR_S

DEPTHS = (50., 50., 900., 2500., 2500.)
SPEED = 50.  # m/day
LENGTH = 500.  # m
STEP_S = YEAR_S//16


@dataclass(frozen=True)
class Snapshot:
    case: str
    time_s: int
    layers: tuple

    def checkpoint(self):
        return json.dumps([self.case, self.time_s, [c2.checkpoint(w) for w in self.layers]],
                          allow_nan=False, separators=(",", ":"))

    @classmethod
    def restore(cls, payload):
        case, seconds, encoded = json.loads(payload)
        obj = cls(case, seconds, tuple(c2.restore(s) for s in encoded))
        validate(obj)
        return obj


def validate(s):
    if (s.case not in ("E1", "E3", "E4", "E5", "E6", "E7", "E8", "E9", "E10", "E10off")
            or type(s.time_s) is not int or s.time_s < 0 or len(s.layers) != len(DEPTHS)):
        raise ValueError("Invalid snapshot key")
    for i, layer in enumerate(s.layers):
        if layer.region != "47/"+str(i) or layer.energy != 100.:
            raise ValueError("Unknown cell or work scale")
        c2.validate(layer)


def initial(case):
    layers = []
    for i in range(len(DEPTHS)):
        pulse = i == 0 and case in ("E6", "E7", "E8", "E10", "E10off")
        p = 1.
        groups = {}
        if i == 0:
            if case in ("E4", "E10", "E10off"):
                p = .02
            if case == "E9":
                p = 0.
            if case not in ("E1", "E6", "E7", "E8"):
                groups["a"] = c2.Group(n=0, q=0.)
            if case == "E4":
                groups["b"] = c2.Group(n=0, q=0., phosphorus=.02)
        layers.append(c2.box(groups, region="47/"+str(i), P=p, D=8. if pulse else 0.,
                             DN=.8 if pulse else 0., DP=.08 if pulse else 0.))
    state = Snapshot(case, 0, tuple(layers))
    validate(state)
    return state


def atoms(s):
    """Independent atom and chemical work matrix, amounts in mmol, energy J."""
    rows = []
    for layer in s.layers:
        u = layer.pools
        live = fsum(g.b for g in layer.groups.values())
        reserve = fsum(g.r for g in layer.groups.values())
        ch2o = live + reserve + u["D"] + u["Z"]
        nh3 = u["N"]+u["DN"]+u["ZN"]+fsum(g.nitrogen*g.b for g in layer.groups.values())
        acid = u["P"]+u["DP"]+u["ZP"]+fsum(g.phosphorus*g.b+g.store for g in layer.groups.values())
        rows.append(dict(C=ch2o+u["C"], N=nh3, P=acid,
                         O=ch2o+u["W"]+2*u["C"]+2*u["O"]+2*reserve+4*acid,
                         H=2*ch2o+2*u["W"]+3*acid+3*nh3+2*u["H"],
                         J=100.*(u["H"]+ch2o)))
    return {k: fsum(r[k] for r in rows) for k in "CHONPJ"}


def residual(opening, closing, incoming, heat, unused):
    a, b = atoms(opening), atoms(closing)
    err = {k: b[k]-a[k] for k in a}
    err["J"] += heat+unused-incoming
    for k, v in err.items():
        if not isfinite(v) or abs(v) > (1e-6 if k == "J" else 1e-7):
            raise ArithmeticError((opening.case, opening.time_s, "column closure", k, v))
    return max(abs(err[k]) for k in "CHONP"), abs(err["J"])


@dataclass(frozen=True)
class Offer:
    opening: str
    duration: int
    closing: str
    journal: str


def propose(s, duration=STEP_S):
    """Pure proposal. Opening debris only, then one C2 step per parcel."""
    validate(s)
    if type(duration) is not int or not 0 < duration <= YEAR_S:
        raise ValueError("Duration must be positive seconds up to one C2 window")
    if s.case == "E5" and any(s.time_s < t < s.time_s+duration for t in (YEAR_S, 2*YEAR_S)):
        raise ValueError("Split at work discontinuity")
    dt = duration/YEAR_S
    work = (500.*dt if s.layers[0].groups and
            not (s.case == "E5" and YEAR_S <= s.time_s < 2*YEAR_S) else 0.)
    staged = [replace(w, pools=w.pools.copy()) for w in s.layers]
    downward = []
    for i, layer in enumerate(s.layers):
        last = i == len(DEPTHS)-1
        if last and s.case != "E8":
            break
        f = -expm1(-SPEED * (duration/86400.) / DEPTHS[i])
        j = i if last else i+1
        for key in ("D", "DN", "DP"):
            destination = ("Z" + key[1:]) if last else key
            q = layer.pools[key]*f
            staged[i].pools[key] -= q
            staged[j].pools[destination] += q
            if q:
                downward.append([i, key, j, destination, q])
    # Old particles delivered from the previous interval can be processed.
    # No new deaths are transferred or available for immediate consumption.
    k = SPEED*365.25/LENGTH if s.case in ("E7", "E10") else 0.
    rules = c2.Rules(capacity=0., recycle=k, burial=0.)
    after, logs, stats = [], [], []
    for i, layer in enumerate(staged):
        try:
            new, log, diag = c2.step(layer, work if not i else 0., 1., dt, rules, 288.)
            for key, value in new.pools.items():
                if not isfinite(value) or value < 0:
                    raise ArithmeticError((key, value))
            # Mobile P recovered from prior detritus, excluding new internal stores.
            diag["returned_P"] = layer.pools["DP"] - new.pools["DP"] + fsum(
                r["give_DP"] for r in log.values())
        except (ValueError, ArithmeticError) as exc:
            raise ArithmeticError((s.case, s.time_s, i, "C2 settlement", str(exc))) from exc
        after.append(new)
        logs.append(log)
        stats.append(diag)
    next_state = Snapshot(s.case, s.time_s+duration, tuple(after))
    heat = fsum(d["heat"] for d in stats)
    unused = fsum(d["unused"] for d in stats)
    errors = residual(s, next_state, work, heat, unused)
    journal = dict(start_s=s.time_s, end_s=next_state.time_s, settled=downward, cells=stats,
                   groups=logs, incoming=work, heat=heat, unused=unused, residual=errors)
    return Offer(s.checkpoint(), duration, next_state.checkpoint(),
                 json.dumps(journal, sort_keys=True, allow_nan=False))


class Owner:
    """Snapshot authority for one column. No second application of journal deltas."""
    def __init__(self, state):
        self._data = state.checkpoint()
        Snapshot.restore(self._data)

    def state(self):
        return Snapshot.restore(self._data)

    def confirm(self, offer):
        if offer.opening != self._data:
            raise ValueError("Stale, foreign or already applied offer")
        if offer != propose(self.state(), offer.duration):
            raise ValueError("Offer diverges from authorized C2/C4 settlement")
        self._data = offer.closing
        return json.loads(offer.journal)
