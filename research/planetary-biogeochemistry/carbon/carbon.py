"""One global finite inventory control. Units and assumptions in README.md."""
from collections import defaultdict
from decimal import Decimal
from math import exp, expm1, isfinite

YEAR = 31557600
C = ("CO2", "CH4", "DIC", "DOC", "POC", "living", "detritus", "soil",
     "carbonate", "organicSediment", "crust", "mantle")
ORGANIC = ("DOC", "POC", "living", "detritus", "soil", "organicSediment")
INITIAL = dict(zip(C, (1., .01, 10., .1, .1, 0., .1, .2, 20., 1., 50., 100.)))
INITIAL.update(CaSiO3=50., aqueousCa=10., dissolvedSi=0., mantleCa=0., O2=1., TA=10.)
CA = ("CaSiO3", "aqueousCa", "carbonate", "crust", "mantleCa")

# Signed coefficients per mol extent. Carbonate and crust contain Ca and C.
LANES = {
    "silicate": dict(CO2=-2, CaSiO3=-1, DIC=2, aqueousCa=1, TA=2, dissolvedSi=1),
    "carbonateRock": dict(CO2=-1, crust=-1, DIC=2, aqueousCa=1, TA=2),
    "precipitation": dict(aqueousCa=-1, DIC=-1, TA=-2, carbonate=1),
    "dissolution": dict(aqueousCa=1, DIC=1, TA=2, carbonate=-1),
    "lithification": dict(carbonate=-1, crust=1),
    "subduction": dict(crust=-1, mantle=1, mantleCa=1),
    "degassing": dict(mantle=-1, CO2=1),
    "methaneOxidation": dict(CH4=-1, O2=-2, CO2=1),
    "gross": dict(DIC=-1, living=1, O2=1),
    "respiration": dict(living=-1, O2=-1, DIC=1),
    "death": dict(living=-1, detritus=1),
    "leaching": dict(soil=-1, DOC=1),
    "suspension": dict(detritus=-1, POC=1),
    "solubilization": dict(POC=-1, DOC=1),
    "remineralization": dict(DOC=-1, O2=-1, DIC=1),
    "burial": dict(POC=-1, organicSediment=1),
    "exposure": dict(organicSediment=-1, soil=1),
}
CASES = {
    "baseline": {}, "noLand": {"land": 0.}, "noRunoff": {"rain": 0.},
    "noDegas": {"volcanic": 0.}, "volcanic": {"volcanic": 4.},
    "weakRenewal": {"renewal": .01}, "fastWeathering": {"yieldFactor": 2.},
    "frozen": {"ice": True}, "thaw": {"thaw": True}, "halfLand": {"land": .5},
    "slowDelivery": {"contact": .1}, "organic": {"gross": 1.e-5},
    "doubleCO2": {"CO2": 2.}, "halfDIC": {"DIC": 5.},
    "warmDouble": {"CO2": 2., "tempC": 18.},
    "coldIceDouble": {"CO2": 2., "tempC": 5., "ice": True},
    "old": {"age": 10.}, "halfRain": {"rain": .5},
    "biotic": {"gross": 1.e-5, "biotic": 2.},
}


def opening(cfg):
    b = INITIAL.copy()
    for key in ("CO2", "DIC"):
        amount = cfg.get(key, b[key])
        b["mantle"] += b[key] - amount
        b[key] = amount
    return b


def check_state(b):
    if b.keys() != INITIAL.keys() or not all(type(v) in (float, int) and
                                            isfinite(v) and v >= 0 for v in b.values()):
        raise ValueError("invalid carbon state")


def isotope(heavy, light, standard=None, *, ratio=False):
    """Use only supplied isotope inventories. No implicit fractionation."""
    if heavy is None or light is None or (not ratio and standard is None):
        return None
    if not all(isfinite(x) and x >= 0 for x in (heavy, light)):
        raise ValueError("invalid isotope amount")
    if not light:
        return None
    r = heavy / light
    if ratio:
        return r
    if not isfinite(standard) or standard <= 0:
        raise ValueError("invalid isotope standard")
    return 1000 * (r / standard - 1)


def fluxes(b, cfg, start, dt):
    """Unconstrained *amounts* over dt in Julian years using opening donors."""
    frozen = cfg.get("ice", False) or (cfg.get("thaw", False) and start < 500000 * YEAR)
    contact = cfg.get("contact", 1.)
    land = cfg.get("land", 1.) * cfg.get("rain", 1.) * (not frozen)
    renewal = cfg.get("renewal", 1.)
    t = cfg.get("tempC", 15.) + 273.15
    w = land * cfg.get("yieldFactor", 1.) * renewal / (1 + cfg.get("age", 0.))
    w *= exp((40000/8.314462618) * (1/288.15 - 1/t)) * b["CO2"] ** .3
    if cfg.get("gross", 0.) > 0:
        w *= cfg.get("biotic", 1.)

    def remove(pool, rate):
        return -b[pool] * expm1(-dt * rate)

    return {
        "silicate": dt * 2e-6 * w, "carbonateRock": dt * 1e-6 * w,
        "precipitation": remove("DIC", 1e-6),
        "dissolution": remove("carbonate", 1e-7),
        "lithification": remove("carbonate", 1e-7),
        "subduction": remove("crust", 1e-8 * renewal),
        "degassing": remove("mantle", 3e-8 * cfg.get("volcanic", 1.)),
        "methaneOxidation": remove("CH4", 1e-4),
        "gross": dt * cfg.get("gross", 0.), "respiration": remove("living", 1e-5),
        "death": remove("living", 1e-5), "leaching": remove("soil", land * 1e-5),
        "suspension": remove("detritus", 1e-5),
        "solubilization": remove("POC", 1e-5),
        "remineralization": remove("DOC", 1e-5),
        "burial": remove("POC", 1e-5 * contact),
        "exposure": remove("organicSediment", 1e-8 * renewal),
    }


def advance(stock, cfg, start, end, reverse=False):
    check_state(stock)
    if type(start) is not int or type(end) is not int or start < 0 or end <= start:
        raise ValueError("physical time")
    if cfg.get("thaw") and start < 500000 * YEAR < end:
        raise ValueError("split at melt boundary")
    b = stock.copy()
    amounts = fluxes(b, cfg, start, (end - start)/YEAR)
    if amounts.keys() != LANES.keys():
        raise ValueError("unaccounted process")
    postings = {}
    for key in (reversed(LANES) if reverse else LANES):
        lane = LANES[key]
        q = amounts[key]
        if not isfinite(q) or q < 0:
            raise ValueError((start, key, "invalid request"))
        realized = min(q, *(b[k]/-n for k, n in lane.items() if n < 0))
        for k, n in lane.items():
            b[k] += n * realized
            if b[k] < 0 or not isfinite(b[k]):
                raise ArithmeticError((start, k, key))
        postings[key] = realized
    return b, postings


# Independent metamorphic checks on the transfer matrix and Decimal stock replay.
def checks(b):
    return {"C": sum(b[k] for k in C),
            "Ca": sum(b[k] for k in CA),
            "Si": b["CaSiO3"] + b["dissolvedSi"],
            "charge": b["TA"] - 2*b["aqueousCa"],
            "electron": b["O2"] - sum(b[k] for k in ORGANIC) - 2*b["CH4"]}


def audit_matrix():
    for key, lane in LANES.items():
        for label, x in checks(defaultdict(int, lane)).items():
            if x:
                raise ArithmeticError((0, label, key))


def replay(name, stepsize=1000, years=1000000, seconds=None, reverse=False):
    cfg = CASES[name]
    horizon = years*YEAR if seconds is None else seconds
    b = opening(cfg)
    check_state(b)
    expected = {k: Decimal(str(v)) for k, v in b.items()}
    initial = expected.copy()
    turnover = dict.fromkeys(b, Decimal(0))
    cumulative = dict.fromkeys(LANES, Decimal(0))
    opening_checks = checks(expected)
    streak, plateau, start = 0, None, 0
    peak = dict.fromkeys([*opening_checks, "stock"], Decimal(0))
    while start < horizon:
        end = min(start + stepsize*YEAR, horizon)
        prior = b
        b, amounts = advance(b, cfg, start, end, reverse)
        last = {}
        for op, q in amounts.items():
            d = Decimal(str(q))
            cumulative[op] += d
            for k, n in LANES[op].items():
                expected[k] += n*d
                turnover[k] += abs(n*d)
                last[k] = op
        actual = {k: Decimal(str(v)) for k, v in b.items()}
        for k in actual:
            error = abs(expected[k] - actual[k])
            peak["stock"] = max(peak["stock"], error)
            if error > Decimal("1e-10") * max(1, initial[k], turnover[k]):
                raise ArithmeticError((end, k, last.get(k), "stock replay"))
        for k, total in checks(actual).items():
            error = abs(total - opening_checks[k])
            peak[k] = max(peak[k], error)
            if error > Decimal("1e-10") * max(1, abs(opening_checks[k])):
                raise ArithmeticError((end, k, "aggregate"))
        if end-start == 1000*YEAR:
            quiet = all(abs(b[k] - prior[k]) < 1e-4 * max(1., prior[k])
                        for k in ("CO2", "DIC", "carbonate"))
            streak = streak+1 if quiet else 0
            if plateau is None and streak >= 10:
                plateau = end
        start = end
    return b, {k: float(v) for k, v in cumulative.items()}, peak, plateau
