"""Exact one-guild audit for two adjacent GENESIS earthOcean observations."""


def _check(condition, reason):
    if not condition:
        raise ValueError(reason)


def _uint(value, limit=3_000_000):
    _check(type(value) is int and 0 <= value <= limit, "invalid integer or range")
    return value


def _opening(row):
    counts = [_uint(x["count"], 1_000_000) for x in row["lines"]]
    _check(len(counts) == 4 and sum(counts) == counts[1], "expected chemical guild only")
    for field in ("herbivores", "predators", "eatenBasalMilli", "eatenHerbivoreMilli"):
        _check(row.get("foodWeb", {}).get(field, 0) == 0, "unsupported trophic interaction")
    b = row["biomass"]
    live = [_uint(x) for x in b["livingMmol"]]
    _check(len(live) == 6 and sum(live) == live[1] <= 4*counts[1], "invalid live stock")
    detritus = _uint(b["detritusMmol"])
    bound = _uint(row["prebiotic"]["boundMmol"])
    _check(live[1]+detritus+bound == _uint(row["cMmol"]), "carbon partition")
    return counts[1], live[1], detritus, bound


def allocate(opening, founder, supply, count, turnover_carry=0, uptake_carry=0,
             assimilation_permille=700):
    """Single-guild allocation from already debited supply, in integer mmol C."""
    quota = 4 * _uint(count, 1_000_000)
    initial = _uint(opening) + _uint(founder)
    _check(founder <= quota and founder % 4 == 0, "invalid founder carbon")
    _uint(initial+_uint(supply))
    aged, carry = divmod(initial+_uint(turnover_carry, 19), 20)
    remaining = min(quota, initial-aged)
    room = quota-remaining
    offer = min(room, supply)
    efficiency = _uint(assimilation_permille, 1000)
    uptake, fraction = divmod(offer*efficiency+_uint(uptake_carry, 999), 1000)
    # The offer never exceeds room, and a residual alone cannot buy a unit.
    live = remaining+uptake
    turnover = initial-remaining
    detritus = supply-uptake+turnover
    return dict(count=count, opening=opening, founder=founder, supply=supply, ceiling=quota,
                turnover=turnover, uptake=uptake, live=live, detritus=detritus,
                shortfall=quota-live, support=1000*live//quota if quota else 0,
                turnover_carry=carry if remaining else 0,
                uptake_carry=fraction if live < quota and efficiency else 0)


def audit_pair(previous, current, assimilation_permille=700):
    """Return exact balances, raising ValueError on discrepancies or missing data."""
    try:
        tick = _uint(current["tick"], 512)
        _check(tick == _uint(previous["tick"], 511)+1, "nonconsecutive observations")
        _, opening, debris, old_bound = _opening(previous)
        count, live, detritus, bound = _opening(current)
        g, p = current["geology"], current["prebiotic"]
        dark = _uint(current["hydrothermal"]["fixedMmol"])
        allocated = _uint(p["inputMmol"])
        released = _uint(p["releasedMmol"])
        transferred = _uint(p["transferredMmol"])
        founder = _uint(p["founderCarbonMmol"])
        _check(allocated <= dark and old_bound+allocated == bound+released+transferred,
               "precursor balance")
        _check(founder <= transferred and bool(founder) == bool(transferred),
               "transfer to surviving founders")
        if "marine" in current:
            sources = current["marine"]["sources"]
            for field in ("inputMmol", "releasedMmol", "transferredMmol", "founderCarbonMmol", "boundMmol"):
                _check(sum(_uint(site[field]) for site in sources) == p[field], "source sum "+field)
            for site in sources:
                f, t = site["founderCarbonMmol"], site["transferredMmol"]
                _check(f % 4 == 0 and f <= t and bool(f) == bool(t), "site transfer")
                if t:
                    _check(site["firstPopulation"] == tick and not site["boundMmol"] and
                           t//4 == site["quota"], "source retirement")
                    if "chemical" in current.get("ecosystems", {}):
                        k = _uint(site["region"], 64)-1
                        _check(k >= 0 and f <= 4*current["ecosystems"]["chemical"][k],
                               "survivor capacity")
        withdrawn = _uint(current["oxidizedMmol"])+_uint(g["burialFluxMmol"])
        _check(withdrawn <= debris, "opening detritus exhausted")
        additions = _uint(current["fixedMmol"])+dark+_uint(g["returnedCMmol"])
        supply = debris-withdrawn+additions-allocated+released+transferred-founder
        b = previous["biomass"]
        out = allocate(opening, founder, supply, count, b["turnoverCarry"][1],
                       b["assimilationCarry"][0], assimilation_permille)
        residual = current["cMmol"] - (previous["cMmol"]+additions-withdrawn)
        _check(residual == 0, "reduced carbon balance")
        out.update(tick=tick, transferred=transferred, bound=bound, residual=residual)
        _check((live,detritus) == (out["live"],out["detritus"]), "closing labels")
        b = current["biomass"]
        for field, key in (("supportPermille","support"), ("turnoverMmol","turnover"),
                           ("uptakeMmol","uptake")):
            _check(_uint(b[field]) == out[key], field)
        _check(b["turnoverCarry"] == [0,out["turnover_carry"],0,0,0,0], "turnover carry")
        _check(b["assimilationCarry"] == [out["uptake_carry"],0,0], "uptake carry")
        for field in ("grazedMmol", "huntedMmol", "herbivoreGainMmol", "predatorGainMmol"):
            _check(b[field] == 0, "unexpected "+field)
        return out
    except (KeyError, TypeError, IndexError) as error:
        raise ValueError("Incomplete earthOcean row") from error
