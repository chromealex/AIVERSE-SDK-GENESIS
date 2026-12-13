"""Finite N, Fe and S transfers in one C3 liquid compartment. See REDOX.md."""
from collections import defaultdict
from math import fsum, isclose, isfinite
from sys import float_info


def pools():
    """Synthetic 1000 kg fixture, mol atoms except molecular O2 and H2 equivalents."""
    return {
        "N.n2": 1., "N.nh4": 1e-4, "N.no2": 1e-5, "N.no3": .01,
        "N.organic": .001, "N.buried": 0.,
        "Fe.vent": .01, "Fe.II": .001, "Fe.III": 0., "Fe.oxide": .01,
        "S.vent": .01, "S.sulfide": 0., "S.sulfate": 1., "S.zero": 0.,
        "Fe.fes": 0., "S.fes": 0., "Fe.pyrite": 0., "S.pyrite": 0.,
        "O2.air": 1., "O2.aq": .2, "O2.used": 0.,
        "H2.aq": .01, "H2.used": 0.,
    }


# Per mol of reaction extent. Atomic labels belonging to one solid move together.
OXY = ("O2.aq", "O2.used")
GAS = ("O2.air", "O2.used")
DONOR = ("H2.aq", "H2.used")
REACTIONS = {
    "vent_fe": [("Fe.vent", "Fe.II", 1)],
    "vent_s": [("S.vent", "S.sulfide", 1)],
    "lightning": [("N.n2", "N.no2", 1), (*GAS, .75)],
    "photo": [("N.n2", "N.no3", 1), (*GAS, 1.25)],
    "fixation": [("N.n2", "N.nh4", 1), (*DONOR, 1.5)],
    "mineralization": [("N.organic", "N.nh4", 1)],
    "burial": [("N.organic", "N.buried", 1)],
    "ammonia_oxidation": [("N.nh4", "N.no2", 1), (*OXY, 1.5)],
    "nitrite_oxidation": [("N.no2", "N.no3", 1), (*OXY, .5)],
    "denitrification": [("N.no3", "N.n2", 1), (*DONOR, 2.5)],
    "anammox": [("N.nh4", "N.n2", 1), ("N.no2", "N.n2", 1)],
    "oxidation": [("Fe.II", "Fe.III", 1), (*OXY, .25)],
    "hydrolysis": [("Fe.III", "Fe.oxide", 1)],
    "iron_reduction": [("Fe.oxide", "Fe.II", 1), (*DONOR, .5)],
    "sulfate_reduction": [("S.sulfate", "S.sulfide", 1), (*DONOR, 4)],
    "sulfide_oxidation": [("S.sulfide", "S.sulfate", 1), (*OXY, 2)],
    "sulfidation": [("Fe.oxide", "Fe.II", 2), ("S.sulfide", "S.zero", 1)],
    "fes": [("Fe.II", "Fe.fes", 1), ("S.sulfide", "S.fes", 1)],
    "pyrite": [("Fe.fes", "Fe.pyrite", 1), ("S.fes", "S.pyrite", 1),
               ("S.zero", "S.pyrite", 1)],
    "weathering": [("Fe.pyrite", "Fe.II", 1), ("S.pyrite", "S.sulfate", 2),
                   (*OXY, 3.5)],
}
ANOXIC = ("denitrification", "anammox", "iron_reduction", "sulfate_reduction")
BIO = ("fixation", "mineralization", "ammonia_oxidation", "nitrite_oxidation", *ANOXIC)


def example():
    """Synthetic capacities (mol extent/kg solution/year), no metabolism granted."""
    rates = dict.fromkeys(REACTIONS, 1e-7)
    rates.update(lightning=1e-10, photo=1e-10, vent_fe=1e-8, vent_s=1e-8)
    return {"metabolism": [], "rates": rates}


def _valid(value):
    return type(value) in (float, int) and 0 <= value <= float_info.max


def step(box, env, dt, cfg, move):
    """Use only opening stocks. The owner supplies a synchronous move callback."""
    rates, active, kg = cfg["rates"], cfg["metabolism"], env["kg"]
    if (rates.keys() != REACTIONS.keys() or not set(active).issubset(BIO)
            or not all(_valid(v) for v in (kg, dt, *rates.values()))
            or not all(_valid(box.get(k)) for k in pools())
            or not isclose(box["Fe.fes"], box["S.fes"], rel_tol=1e-12, abs_tol=1e-14)
            or not isclose(box["Fe.pyrite"], .5 * box["S.pyrite"], rel_tol=1e-12, abs_tol=1e-14)):
        raise ValueError("Invalid redox inventory, mineral ratio or capacity")
    if kg == 0:
        return ["redox_no_liquid"]

    requests = {}
    demand = defaultdict(list)
    for name, lanes in REACTIONS.items():
        if name in BIO and name not in active:
            continue
        if name in ANOXIC and box["O2.aq"] > 0:
            continue
        cap = rates[name] * kg * dt
        if not isfinite(cap):
            raise ValueError("Unrepresentable reaction request")
        extent = min(cap, *(box[src] / n for src, _, n in lanes))
        if extent:
            requests[name] = extent
            for src, _, n in lanes:
                demand[src].append(n * extent)

    # Joint rationing of shared donors, keeping every reaction in proportion.
    share = {k: min(1., box[k] / fsum(v)) for k, v in demand.items() if fsum(v)}
    remaining = box.copy()
    plan = []
    for name, extent in requests.items():
        lanes = REACTIONS[name]
        amount = extent * min(share.get(src, 1.) for src, _, _ in lanes)
        amount = min(amount, *(remaining[src] / n for src, _, n in lanes))
        for src, dst, n in lanes:
            debit = min(remaining[src], amount * n)
            remaining[src] -= debit
            if debit:
                plan.append((src, dst, debit))

    for src, dst, debit in plan:
        move(src, dst, debit)
    flags = ["redox_synthetic_capacities"]
    if not box["O2.air"]:
        flags.append("anoxic_atmospheric_NOx_unresolved")
    return flags
