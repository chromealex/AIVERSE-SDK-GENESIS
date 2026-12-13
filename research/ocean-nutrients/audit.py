"""Independent audit protocol for complete scenario exports.

Reconstruct every stock by adding the signed, aggregated transfers with
80-digit decimal arithmetic. Require per-stock and per-element agreement
within 1e-11 mol times max(1, opening amount), finite nonnegative stocks,
one positive amount per directed edge, element identity, FeS and FeS2
stoichiometry, paired anammox and pyrite lanes, oxidant and donor budgets.
For time-series exports check every phase, time, funded C2 growth ceiling
and associated elemental uptake within the same absolute/relative tolerance.
Require the concentration conversion within 1e-11 * max(1, expected)
in micromoles/kg, null when dry, and a complete or explicitly withheld SDK
pair. No exclusions. A successful aggregate audit cannot prove the ordering
of individual debits, which needs the separate transactional step tests.
"""
from decimal import Decimal as D, localcontext
import json
from pathlib import Path


def _require(condition, label):
    if not condition:
        raise ValueError(label)


def _number(value, signed=False):
    _require(type(value) in (float, int), "numeric field required")
    x = D(str(value))
    _require(x.is_finite() and (signed or x >= 0), "invalid amount")
    return x


def _match(actual, expected, label, scale=None):
    if scale is None:
        scale = abs(expected)
    _require(abs(actual - expected) <= D("1e-11") * max(1, scale), label)


def _redox(flows):
    def q(src, dst):
        return flows.get((src, dst), D(0))

    _match(q("N.nh4", "N.n2"), q("N.no2", "N.n2"), "unpaired anammox")
    _match(q("Fe.II", "Fe.fes"), q("S.sulfide", "S.fes"), "FeS formation")
    for source in ("S.fes", "S.zero"):
        _match(q(source, "S.pyrite"), q("Fe.fes", "Fe.pyrite"), "pyrite formation")
    weather = q("Fe.pyrite", "Fe.II")
    _match(q("S.pyrite", "S.sulfate"), 2 * weather, "pyrite oxidation")
    air = (3*q("N.n2", "N.no2") + 5*q("N.n2", "N.no3")) / 4
    water = (6*q("N.nh4", "N.no2") + 2*q("N.no2", "N.no3")
             + q("Fe.II", "Fe.III") + 8*q("S.sulfide", "S.sulfate") + 14*weather) / 4
    # Subtract the non-H2-driven reduction from sulfidation.
    reduction = q("Fe.oxide", "Fe.II") - 2*q("S.sulfide", "S.zero")
    _require(reduction >= D("-1e-11"), "missing Fe reduction")
    donor = (3*q("N.n2", "N.nh4") + 5*q("N.no3", "N.n2")
             + reduction + 8*q("S.sulfate", "S.sulfide")) / 2
    _match(q("O2.air", "O2.used"), air, "atmospheric oxidant")
    _match(q("O2.aq", "O2.used"), water, "dissolved oxidant")
    _match(q("H2.aq", "H2.used"), donor, "reductant")


def _sample(closing, sample):
    kg = _number(sample["liquidSolutionKg"])
    _require(sample["phase"] in (("liquid", "brine") if kg else ("dry", "ice")), "phase")
    patch = sample["oceanAlkalinity"]
    pair = {}
    for stock, name in (("P.aq", "phosphate"), ("Si.aq", "silicate")):
        amount = closing[stock]
        _match(_number(sample[name+"Mol"]), amount, stock + " sample")
        field = name + "UmolKg"
        if kg:
            pair[field] = amount * 1000000 / kg
            _match(_number(sample[field]), pair[field], field)
        else:
            _require(sample[field] is None and amount == 0, "dry solution")
    _require(isinstance(patch, dict), "patch")
    if patch:
        _require(kg and patch.keys() == pair.keys() and not sample["reasons"], "SDK pairing")
        for field, expected in pair.items():
            _match(_number(patch[field]), expected, "SDK " + field)
            _require(_number(patch[field]) <= 10000, "SDK limits")
        _require(_number(sample["seaPressureDbar"]) == 0 and
                 33 <= _number(sample["salinity"]) <= 40 and
                 -2 <= _number(sample["temperatureC"], True) <= D("39.85"), "surface range")
    else:
        _require(bool(sample["reasons"]), "missing SDK reason")


def _history(case, flows):
    elapsed = D(0)
    active = D(0)
    for row in case["schedule"]:
        env, sample = row["env"], row["sample"]
        _require(type(row["steps"]) is int and row["steps"] > 0, "step count")
        duration = _number(row["dtYr"]) * row["steps"]
        _require(duration > 0, "empty interval")
        elapsed += duration
        if _number(env["kg"]):
            active += duration
        _match(_number(sample["modelYear"]), elapsed, "time")
        for field, forcing in (("liquidSolutionKg", "kg"), ("phase", "phase"),
                               ("regionId", "region"), ("reservoirId", "reservoir"),
                               ("temperatureC", "tempC"), ("salinity", "sp"),
                               ("seaPressureDbar", "dbar"), ("source", "source")):
            _require(sample[field] == env[forcing], field + " forcing")
        _sample({"P.aq": _number(sample["phosphateMol"]),
                 "Si.aq": _number(sample["silicateMol"])}, sample)
    _require(case["schedule"] and case["schedule"][-1]["sample"] == case["sample"],
             "missing final sample")
    rows = case["cfg"]["c2"].get("cohorts", {})
    grants = case["grantedMolC"]
    _require(grants.keys() == (rows.keys() if active else set()), "unknown C2 grant")
    expected = {}
    for cid, value in grants.items():
        grant, row = _number(value), rows[cid]
        potential = active * _number(row["growthMolCyr"])
        energy = active * _number(row["energyJyr"])
        cost = grant * _number(row["costJmolC"])
        _require(grant <= potential + D("1e-11") * max(1, potential), "growth overrun")
        _require(cost <= energy + D("1e-11") * max(1, energy), "energy overrun")
        for e, quota in row["quota"].items():
            expected[e + ".bio_" + cid] = grant * _number(quota)
    sources = {"N": "N.nh4", "S": "S.sulfate", "Fe": "Fe.II"}
    for (src, dst), amount in flows.items():
        if ".bio_" in dst:
            e = dst.split(".")[0]
            _require(src == sources.get(e, e + ".aq"), "inaccessible uptake")
            _require(dst in expected, "unrequested uptake")
            expected[dst] -= amount
    for name, difference in expected.items():
        _match(difference, D(0), "C2 grant " + name)


def _case(case):
    a, b = [{k: _number(v) for k, v in case[label].items()} for label in ("initial", "final")]
    _require(a.keys() == b.keys(), "changed stock keys")
    element = {}
    for k in a:
        prefix, _, pool = k.partition(".")
        _require(prefix and pool, "invalid pool name")
        element[k] = prefix
    for stocks in (a, b):
        for suffix, n in (("fes", 1), ("pyrite", 2)):
            _match(stocks["S."+suffix], n*stocks["Fe."+suffix], suffix)

    reconstructed = a.copy()
    flows = {}
    for src, dst, amount in case["flows"]:
        _require(src != dst and element[src] == element[dst], "invalid flow")
        _require((src, dst) not in flows, "duplicate edge")
        q = _number(amount)
        _require(q > 0, "empty flow")
        flows[src, dst] = q
        reconstructed[src] -= q
        reconstructed[dst] += q
    for key in a:
        _match(b[key], reconstructed[key], key, a[key])
    residual = case["residual"]
    _require(set(element.values()) == residual.keys(), "missing element")
    for e, value in residual.items():
        opening, closing = [sum(x[k] for k in x if element[k] == e) for x in (a, b)]
        _match(closing, opening, e)
        _match(_number(value, True), closing-opening, "residual " + e, opening)
        _match(_number(value, True), D(0), "residual bound " + e, opening)
    _redox(flows)
    _sample(b, case["sample"])
    if any(k in case for k in ("schedule", "grantedMolC", "cfg")):
        _history(case, flows)


def check(results):
    _require(isinstance(results, dict) and results, "missing scenarios")
    with localcontext() as ctx:
        ctx.prec = 80
        for name, case in results.items():
            try:
                _case(case)
            except (TypeError, AttributeError, KeyError, ValueError, ArithmeticError) as exc:
                raise ValueError(f"{name}: {exc}") from exc


if __name__ == "__main__":
    data = json.loads(Path(__file__).with_name("results.json").read_text())
    check(data)
    print(f"{len(data)} scenarios verified")
