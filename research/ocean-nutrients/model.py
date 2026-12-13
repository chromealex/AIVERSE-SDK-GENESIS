"""One-way C3 forcing and conservative nutrient accounting. See METHOD.md."""
from collections import defaultdict
from copy import deepcopy
from math import exp, expm1, fsum, isfinite
import csv
from pathlib import Path

import minerals
import redox
import c2


def number(x, low=0, high=1e40):
    if type(x) not in (float, int) or not low <= x <= high or not isfinite(x):
        raise ValueError(f"value outside [{low}, {high}]")
    return x


def trace_catalog():
    with Path(__file__).with_name("trace.csv").open(encoding="utf-8") as f:
        return {r["element"]: r for r in csv.DictReader(f)}


def totals(box):
    groups = defaultdict(list)
    for k, v in box.items():
        element, pool = k.split(".", 1)
        if not element or not pool:
            raise ValueError("unlabelled stock")
        groups[element].append(number(v))
    return {e: fsum(a) for e, a in groups.items()}


def mass_error(before, after):
    a, b = totals(before), totals(after)
    if a.keys() != b.keys():
        raise ValueError("element set changed")
    residual = {e: b[e] - a[e] for e in a}
    if any(abs(x) > 1e-11 * max(1, a[e]) for e, x in residual.items()):
        raise ArithmeticError("element imbalance")
    return residual


def liquid(env):
    phase = env["phase"]
    wet = number(env["kg"]) > 0
    if phase not in ("liquid", "brine", "ice", "dry") or wet != (phase in ("liquid", "brine")):
        raise ValueError("inconsistent liquid mass or phase")
    number(env["tempC"], -273.15, 100)
    number(env["sp"], 0, 250)
    number(env["dbar"], 0, 12000)
    return wet


def sample(box, env, year, flags=()):
    """Return individual diagnostics and a separate all-or-neither SDK patch."""
    out = {"regionId": env.get("region"), "reservoirId": env.get("reservoir"),
           "modelYear": year, "source": env.get("source"), "phase": env.get("phase"),
           "temperatureC": env.get("tempC"), "salinity": env.get("sp"),
           "seaPressureDbar": env.get("dbar"), "liquidSolutionKg": env.get("kg"),
           "uncertaintyUmolKg": None, "flags": sorted(set(flags) | {"uncertaintyUnknown"})}
    issues = [k for k, v in out.items() if v in (None, "") and k != "uncertaintyUmolKg"]
    if env.get("phase") == "unknown":
        issues.append("phase")
    if issues:
        issues = ["missing:" + k for k in issues]
    elif not liquid(env):
        issues.append("noLiquid")
    else:
        number(year)
    missing = []
    patch = {}
    for key, name in (("P.aq", "phosphate"), ("Si.aq", "silicate")):
        mol = box.get(key)
        if mol is not None:
            number(mol)
        out[name + "Mol"] = mol
        value = None
        if mol is None:
            missing.append("missing:" + key)
        elif not issues:
            value = number(mol) * 1e6 / number(env["kg"], 1e-60)
            patch[name + "UmolKg"] = value
        out[name + "UmolKg"] = value
    issues.extend(missing)
    if any(v > 10000 for v in patch.values()):
        issues.append("outsideNutrientRange")
    if patch and (env["dbar"] != 0 or not 33 <= env["sp"] <= 40 or
                  not -2 <= env["tempC"] <= 39.85):
        issues.append("outsideSurfaceDomain")
    elif patch and env["tempC"] < 0:
        # Same zero-pressure check as Seawater.h and MarineAlkalinity.h.
        def frozen(t, sp):
            limit = .99975 * sp * (-.0575 + .001710523 * sp**.5 - .0002154996 * sp)
            return t < limit
        t, sp = env["tempC"], env["sp"]
        if frozen(t, sp) or frozen(int(273150.5 + t*1000)/1000 - 273.15, int(sp*1000+.5)/1000):
            issues.append("belowSurfaceFreezing")
    out.update(oceanAlkalinity={} if issues else patch, reasons=issues)
    return out


def transport(cells, edges, dissolved):
    """C3 provides directed kg solution per interval. No volume reconstruction."""
    sent, delta, log = defaultdict(list), defaultdict(list), []
    dissolved = tuple(dissolved)
    if len(set(dissolved)) != len(dissolved):
        raise ValueError("duplicate advected species")
    for a, b, kg in edges:
        source, target = cells[a], cells[b]
        if a == b or not liquid(source["env"]) or not liquid(target["env"]):
            raise ValueError("invalid C3 edge")
        sent[a].append(number(kg))
        if fsum(sent[a]) > source["env"]["kg"]:
            raise ValueError("C3 overdraw")
        for key in dissolved:
            if key not in mobile(source["box"]):
                raise ValueError("immobile stock")
            q = number(source["box"][key]) * (kg / source["env"]["kg"])
            delta[a, key].append(-q)
            delta[b, key].append(q)
            log.append((a, b, key, q))
    result = deepcopy(cells)
    for (a, key), terms in delta.items():
        old = number(cells[a]["box"][key])
        val = fsum([old, *terms])
        if val < -1e-14 * old:
            raise ArithmeticError("C3 negative stock")
        result[a]["box"][key] = number(max(0., val))
    return result, log


def mobile(box):
    return sorted(k for k in box if k.endswith(".aq") or k in
                  ("Fe.II", "Fe.III", "S.sulfide", "S.sulfate", "N.no2", "N.no3", "N.nh4"))


def geology(box, dt, g, move):
    """Finite supply and runoff experiment. All coefficients are explicit inputs."""
    for k in ("landM2", "rainMyr", "runoffMyr", "ageYr", "renewalYr", "erosionYr",
              "volcanicYr", "co2Pa", "bioticFactor", "flushPerM", "ventSiYr"):
        number(g[k])
    if g["runoffMyr"] > g["rainMyr"]:
        raise ValueError("closed catchment runoff exceeds rainfall")
    exposed = g["landM2"] * (1 - number(g["glacier"], 0, 1))
    contact = exposed * g["runoffMyr"]
    t = number(g["tempC"], -50, 80) + 273.15
    h = number(g["pH"], 0, 14)
    fresh = g["renewalYr"] + g["volcanicYr"] + g["erosionYr"]
    for e in ("P", "Si"):
        a = g[e]
        for k in ("molM3", "ageScaleYr", "eaJmol", "order", "co2Order"):
            number(a[k])
        age = 1 + g["ageYr"] / number(a["ageScaleYr"], 1e-30)
        kinetic = exp(number(a["eaJmol"], 0, 2e5) / 8.314462618 * (1/288.15 - 1/t))
        kinetic *= 10 ** ((7 - h) * number(a["order"], 0, 2))
        kinetic *= (g["co2Pa"] / 40) ** number(a["co2Order"], 0, 2)
        q = contact * a["molM3"] * kinetic * g["bioticFactor"] / age
        rock, reg, river = (e + "." + k for k in ("rock", "regolith", "river"))
        if exposed:
            move(rock, reg, box[rock] * -expm1(-fresh * dt))
            old = box[river]
            added = min(box[reg], number(q) * dt)
            move(reg, river, added)
            x = g["flushPerM"] * g["runoffMyr"] * dt
            fraction = -expm1(-x)
            if g.get("uniformInput", False):
                # Exact integral for a constant load. Series avoids cancellation.
                fresh_export = 1 - fraction/x if x > 1e-5 else x*(.5 - x/6 + x*x/24)
                export = old * fraction + added * fresh_export
            else:
                export = box[river] * fraction
            move(river, e + ".aq", min(box[river], export))
    move("Si.vent", "Si.aq", box["Si.vent"] * -expm1(-g["ventSiYr"] * dt))


def advance(state, env, dt, cfg):
    """Transactional year step. Each output owns one new snapshot, no hidden state."""
    number(dt, 1e-30)
    wet = liquid(env)
    out = deepcopy(state)
    box = out["box"]
    totals(box)
    flows, flags, growth = [], [], {}

    def move(src, dst, q):
        if src == dst or src.split(".")[0] != dst.split(".")[0] or number(q) > box[src]:
            raise ValueError("invalid stock debit")
        if q:
            box[src] -= q
            box[dst] += q
            flows.append((src, dst, q))

    # Limiting phase experiment: retain all solute in liquid until the last drop.
    # No freezing or melting temperature is solved here.
    for key in mobile(box):
        trapped = key + "_retained"
        if wet:
            move(trapped, key, box[trapped])
        else:
            move(key, trapped, box[key])
    if wet:
        number(env["pH"], 0, 14)
        move("O2.air", "O2.aq", min(box["O2.air"], dt * number(cfg["oxygenMolYr"])))
        geology(box, dt, cfg["geology"], move)
        flags += redox.step(box, env, dt, cfg["redox"], move)
        flags += minerals.step(box, env, dt, cfg["minerals"], move)
        for e, rates in sorted(cfg["trace"].items()):
            for src, dst, k in (("rock", "aq", "inputYr"), ("aq", "sediment", "lossYr"),
                                ("sediment", "buried", "burialYr")):
                key = e + "." + src
                move(key, e + "." + dst, box[key] * -expm1(-number(rates[k]) * dt))
        if cfg["c2"]:
            growth = c2.step(box, env, dt, cfg["c2"], move)
    out["year"] = number(number(state["year"]) + dt)
    mass_error(state["box"], box)
    return out, flows, flags, growth
