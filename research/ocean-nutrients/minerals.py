"""Offline local P/Si exchange. Units, experimental domains and caveats in MINERALS.md."""

from math import exp, expm1, isfinite, log, sqrt


def pools():
    return dict.fromkeys(("P.aq", "P.onFe", "P.onAl", "P.CaP", "P.deepSolid",
                          "Si.aq", "Si.opal", "Si.clay", "Si.deepSolid"), 0.0)


def example():
    """Synthetic rates per year and forcing. Ca and Al are buffered boundary conditions."""
    return dict(feRate=0.5, maxPPerFe=0.2, alRate=0.1, alSitesUmolKg=0.2,
                alHalfUmolKg=1.0, caRate=0.1, caEqUmolKg=10.0,
                opalRate=0.2, clayRate=0.01, burialRate=0.02)


def fe_kd(si_mm_l):
    """Piecewise linear interpolant of Konhauser et al. (2007), Fig 1C."""
    if si_mm_l <= 0.67:
        return 0.075 + (0.011 - 0.075) * si_mm_l / 0.67
    return 0.011 + (0.002 - 0.011) * (min(si_mm_l, 2.2) - 0.67) / (2.2 - 0.67)


def _ksi(kelvin, sp):
    # Scalar port of src/MarineAlkalinity.h for a separate, prescribed pH_SWS.
    water = 1 - 0.001005 * sp
    i = 0.019924 * sp / water
    return water * exp(-8904.2 / kelvin + 117.4 - 19.334 * log(kelvin)
                       + (-458.79 / kelvin + 3.5913) * sqrt(i)
                       + (188.74 / kelvin - 1.5998) * i
                       + (-12.1652 / kelvin + 0.07871) * i * i)


def opal_umol_kg(temp_c, sp, dbar, ph):
    """Saturation proxy anchored at SP 35, pH 8, zero sea pressure."""
    t = temp_c + 273.15
    ref = 10 ** (6.44 - 968 / t)
    acid = (1 + _ksi(t, sp) * 10**ph) / (1 + _ksi(t, 35) * 1e8)
    return ref * acid * exp(9.9e-6 * dbar * 1e4 / (8.314462618 * t))


def _num(value, lo=0.0, hi=1e60):
    if type(value) not in (int, float) or not lo <= value <= hi or not isfinite(value):
        raise ValueError("outside mineral stress-test envelope")
    return value


# GPU-TWIN: exempt — one scalar offline parcel and callback-based ledger transfers.
def step(box, env, dt, cfg, move):
    """Mutate via synchronous move(src, dst, mol). Call on a liquid parcel only."""
    kg = _num(env["kg"], 1e-60)
    t = _num(env["tempC"], -10, 100)
    s = _num(env["sp"], 0, 250)
    p = _num(env["dbar"], 0, 12000)
    ph = _num(env["pH"], 0, 14)
    rho = _num(env.get("kgL", 1.0), 0.1, 3.0)
    _num(dt)
    for name in (*pools(), "Fe.oxide"):
        _num(box[name])
    for key in example():
        _num(cfg[key])
    if cfg["alHalfUmolKg"] == 0:
        raise ValueError("Al half-saturation must be positive")

    notes = ["conditionalMinerals"]
    if "kgL" not in env:
        notes.append("feKdDensityAssumed")
    if not (0 <= t <= 30 and 33 <= s <= 40 and 6 <= ph <= 10):
        notes.append("mineralExtrapolation")
    if p and not 0 <= t <= 2:
        notes.append("opalPressureExtrapolation")

    def fraction(key):
        return -expm1(-dt * cfg[key])

    def exchange(aq, solid, signed):
        if signed > 0 and box[aq]:
            move(aq, solid, min(signed, box[aq]))
        elif signed < 0 and box[solid]:
            move(solid, aq, min(-signed, box[solid]))

    # Compare total dissolved Si to the effective saturation inventory.
    sat = kg * 1e-6 * opal_umol_kg(t, s, p, ph)
    excess = box["Si.aq"] - sat
    if excess >= 0:
        exchange("Si.aq", "Si.opal", excess * fraction("opalRate"))
    else:
        u = -excess / sat
        release = box["Si.opal"] * -expm1(-cfg["opalRate"] * u * dt)
        exchange("Si.aq", "Si.opal", -min(-excess, release))
    exchange("Si.aq", "Si.clay", box["Si.aq"] * fraction("clayRate"))

    # Kd describes the ratio sorbed P / oxide Fe per micromole P per litre.
    si = 1e3 * rho * box["Si.aq"] / kg
    if si > 2.2:
        notes.append("feKdSiClamped")
    if 1e6 * rho * box["P.aq"] / kg > 10:
        notes.append("feKdPExtrapolation")
    surface = 2 / (1 + 10 ** (ph - 8))
    partition = fe_kd(si) * surface * box["Fe.oxide"] * 1e6 * rho / kg
    total = box["P.aq"] + box["P.onFe"]
    target = min(box["Fe.oxide"] * cfg["maxPPerFe"], total * partition / (1 + partition))
    exchange("P.aq", "P.onFe", (target - box["P.onFe"]) * fraction("feRate"))

    # Solve y = sites * (total-y)/(half+total-y) for the smaller root.
    total = box["P.aq"] + box["P.onAl"]
    sites = kg * 1e-6 * cfg["alSitesUmolKg"]
    half = kg * 1e-6 * cfg["alHalfUmolKg"]
    disc = (sites - total)**2 + half * (half + 2 * (total + sites))
    target = 2 * sites * total / (sites + total + half + sqrt(disc))
    exchange("P.aq", "P.onAl", (target - box["P.onAl"]) * fraction("alRate"))

    excess = box["P.aq"] - kg * 1e-6 * cfg["caEqUmolKg"]
    exchange("P.aq", "P.CaP", excess * fraction("caRate"))
    for name in ("P.onFe", "P.onAl", "P.CaP", "Si.opal", "Si.clay"):
        amount = box[name] * fraction("burialRate")
        if amount:
            move(name, name.split(".")[0] + ".deepSolid", amount)
    return notes
