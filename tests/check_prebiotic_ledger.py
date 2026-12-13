"""Audit carbon labels and the H, O and work ledgers in earthPrebiotic."""
from check_biomass import _divide
from check_geochemistry import balance, sink_energy


def _check(tick, observed, **expected):
    for key, value in expected.items():
        assert observed[key] == value, (tick, key, observed[key], value)


def _redox(row, prev, dark, spent):
    tick = row["tick"]
    g, old = row["geology"], prev["geology"]
    photo, methane, oxidation = row["fixedMmol"], row["reducedMmol"], row["oxidizedMmol"]
    co2, h2 = g["addedCO2Mmol"], g["addedH2Mmol"]
    iron, hydrogen = g["ironSinkMmol"], g["hydrogenSinkMmol"]
    buried, returned = g["burialFluxMmol"], g["returnedCMmol"]
    weather, release = g["weatheredCO2Mmol"], g["returnedCO2Mmol"]
    assert min(photo, dark, methane, oxidation, co2, h2, iron, hydrogen, buried, returned, weather, release) >= 0
    assert photo + dark + methane <= prev["co2Mmol"] + co2, ("CO2 unavailable", tick)
    assert returned <= old["buriedCMmol"] and release <= old["rockCO2Mmol"], tick
    _check(tick, g, externalCO2Mmol=old["externalCO2Mmol"] + co2, externalH2Mmol=old["externalH2Mmol"] + h2,
           externalPotentialJ=-394*g["externalCO2Mmol"], rockCO2Mmol=old["rockCO2Mmol"] + weather - release,
           buriedCMmol=old["buriedCMmol"] + buried - returned, ferrousMmol=old["ferrousMmol"] - 4*iron,
           ferricMmol=old["ferricMmol"] + 2*iron, waterMmol=old["waterMmol"] + 2*hydrogen,
           reducedHydrogenMmol=old["reducedHydrogenMmol"] + h2 - 2*hydrogen,
           geologicalOxygenMmol=old["geologicalOxygenMmol"] + iron + hydrogen,
           sinkPotentialMilliJ=sink_energy(g), dissipatedMilliJ=sink_energy(old) - sink_energy(g),
           dissipatedTotalMilliJ=old["dissipatedTotalMilliJ"] + g["dissipatedMilliJ"])
    assert all(value >= 0 for key, value in g.items() if key.endswith("Mmol")), tick
    ocean = row.get("oceanOxygen", {})
    old_sea = prev.get("oceanOxygen", {}).get("totalMmol", 0)
    used = oxidation if ocean else 0
    assert oxidation <= (old_sea if ocean else prev["oxygenPpm"]), tick
    flux = ocean.get("airToSeaMmol", 0)
    if ocean:
        _check(tick, ocean, consumedMmol=used, totalMmol=old_sea - used + flux)
        assert ocean["totalMmol"] == ocean["surfaceMmol"] + ocean["deepMmol"]
    _check(tick, row, oxygenPpm=prev["oxygenPpm"] + photo - (oxidation-used) - iron - hydrogen - flux,
           co2Mmol=prev["co2Mmol"] + co2 + oxidation + release - weather - photo - dark - methane,
           cMmol=prev["cMmol"] + photo + dark - oxidation + returned - buried,
           h2Mmol=prev["h2Mmol"] - 4*methane - 2*dark, ch4Mmol=prev["ch4Mmol"] + methane,
           h2oMmol=prev["h2oMmol"] + 2*(methane + dark), lightJ=1000*photo,
           dissipatedJ=606*photo, anaerobicJ=131*methane + 80*dark, aerobicJ=394*oxidation,
           potentialJ=-394*(row["co2Mmol"] + g["rockCO2Mmol"]) - 237*row["h2oMmol"] - 51*row["ch4Mmol"])
    assert min(row[k] for k in ("oxygenPpm", "co2Mmol", "cMmol", "h2Mmol", "ch4Mmol", "h2oMmol")) >= 0
    assert 0 <= spent <= row["anaerobicJ"], ("Overspent anaerobic work", tick)
    work = row["anaerobicJ"] - spent + row["aerobicJ"]
    membrane = row.get("membranes", {})
    cost, useful = membrane.get("costJ", 0), membrane.get("usefulJ", work)
    assert min(cost, useful) >= 0 and cost + useful == membrane.get("workJ", work) == work, ("Work", tick)
    if "respiration" in row:
        chemical = (row["anaerobicJ"] - spent)*useful//work if work else 0
        _check(tick, row["respiration"], chemicalPermille=min(1000, 1000*chemical//2620),
               aerobicPermille=min(1000, 1000*(useful-chemical)//19700))
    debit = row["dissipatedJ"] + spent + cost + useful
    assert row["potentialJ"] + debit == prev["potentialJ"] - 394*co2 + row["lightJ"], ("Energy", tick)


def _biomass(row, prev, supply, founder, efficiency):
    """Reconstruct each living label, including the initial endowment before turnover."""
    tick, b, old = row["tick"], row["biomass"], prev["biomass"]
    web = row.get("foodWeb", {})
    capacity = [4*line["count"] for line in row["lines"]]
    capacity.extend(4*web.get(k, 0) for k in ("herbivores", "predators"))
    living = old["livingMmol"].copy()
    living[1] += founder
    grazed, hunted = b["grazedMmol"], b["huntedMmol"]
    for i, (flow, stock, taken) in enumerate((("eatenBasalMilli", sum(living[:2]), grazed),
                                              ("eatenHerbivoreMilli", living[4], hunted))):
        request, fraction = divmod(4*web.get(flow, 0) + old["feedingCarry"][i], 1000)
        assert taken == min(request, stock) >= 0, (tick, flow)
        assert b["feedingCarry"][i] == (fraction if taken < stock else 0), tick
    bites = _divide(grazed, living[:2]) + [0, 0, hunted, 0]
    left = [n-loss for n, loss in zip(living, bites, strict=True)]
    survivors = [min(cap, n-(n+carry)//20) for cap, n, carry in
                 zip(capacity, left, old["turnoverCarry"], strict=True)]
    retired = sum(left)-sum(survivors)
    gaps = [cap-n for cap, n in zip(capacity, survivors, strict=True)]
    uptake, herb, pred = b["uptakeMmol"], b["herbivoreGainMmol"], b["predatorGainMmol"]
    room = [sum(gaps[:4]), gaps[4], gaps[5]]
    offered = [min(supply, room[0]), grazed, hunted]
    assert supply >= 0
    for i, gain in enumerate((uptake, herb, pred)):
        quota, fraction = divmod(efficiency*offered[i] + old["assimilationCarry"][i], 1000)
        assert gain == min(quota, room[i]), ("Assimilation", tick, i)
        assert b["assimilationCarry"][i] == (fraction if efficiency and gain < room[i] else 0), tick
    carry = [(n+old["turnoverCarry"][i]) % 20 if survivors[i] else 0 for i, n in enumerate(left)]
    _check(tick, b, turnoverCarry=carry)
    gains = _divide(uptake, gaps[:4]) + [herb, pred]
    _check(tick, b, turnoverMmol=retired, detritusMmol=supply + retired + grazed + hunted - uptake - herb - pred,
           livingMmol=[n+gain for n, gain in zip(survivors, gains, strict=True)])


def audit_prebiotic_ledger(rows, cfg):
    """Requires every tick starting at zero. Checks both enabled and disabled controls."""
    assert rows and rows[0]["tick"] == 0
    start = rows[0]
    enabled = bool(cfg.get("prebiotic"))
    hydro = enabled or cfg.get("ventReservePermille") or cfg.get("chemosynthesisPermille")
    c, fe, h, o, p = balance(start)
    # Allocation can clip requested stocks when accessible atoms run out.
    assert 0 <= start["co2Mmol"] <= cfg["co2Stock"] and 0 <= start["h2Mmol"] <= cfg["hydrogenStock"]
    _check(0, start, cMmol=0, h2oMmol=0, ch4Mmol=0,
           fixedMmol=0, reducedMmol=0, oxidizedMmol=0)
    assert start.get("oceanOxygen", {}).get("totalMmol", 0) == 0
    _check(0, start["geology"], externalCO2Mmol=0, externalH2Mmol=0, rockCO2Mmol=0, buriedCMmol=0,
           dissipatedTotalMilliJ=0, waterMmol=0, ferricMmol=0)
    initial = start["h2Mmol"] * cfg.get("ventReservePermille", 0) // 1000
    activity_sum = released = requested = bound = 0
    first = -1
    for tick, row in enumerate(rows):
        assert row["tick"] == tick, ("Expected interval 1", tick)
        prev = rows[tick-1] if tick else start
        for key in ("prebiotic", "biomass", "membranes", "oceanOxygen"):
            assert (key in row) == bool(cfg.get(key)), (tick, key)
        g = row["geology"]
        co2, h2 = g["externalCO2Mmol"], g["externalH2Mmol"]
        sea = row.get("oceanOxygen", {}).get("totalMmol", 0)
        assert balance(row) == (c+co2, fe, h+2*h2, o+2*co2-2*sea, p+g["externalPMmol"]), ("Atoms", tick)
        early = enabled and first < 0
        dark = 0
        if hydro:
            vent = row["hydrothermal"]
            water = row["liquidPermille"][0]
            activity = min(row["planet"]["volcanismPermille"], water) if tick else 0
            activity_sum += activity
            available = initial * cfg["ventRatePermille"] * activity_sum // 128000000
            unlocked = min(initial, available)
            if early:
                share = cfg["abioticPermille"] * activity // 1000
            else:
                m = prev.get("membranes", {})
                transport = m["transportPermille"] if any(m.get("sharesPpm", ())) else 1000
                nutrient = row.get("nutrients", {}).get("limitationPermille", 1000)
                cohort = prev["lines"][1]["count"]
                limit = min(water, transport, nutrient, cfg["assimilationPermille"], 1000*cohort//(40+cohort))
                share = cfg["chemosynthesisPermille"] * limit // 1000
            reactions = row["reducedMmol"] + vent["fixedMmol"]
            if cfg.get("processes"):
                # Rejected regional attempts can advance fractional requests
                # without consuming the reactants. Audit actual fluxes instead.
                dark, requested = sum(row["processes"]["fixedC"]), vent["fixationCarry"]
                assert 0 <= requested < 1000
            else:
                dark, requested = divmod(requested + reactions*share, 1000)
            _check(tick, vent, initialReserveMmol=initial, reserveMmol=initial-unlocked,
                   releasedTotalMmol=unlocked, releasedMmol=unlocked-released, activityPermille=activity,
                   fixationPermille=share, fixedMmol=dark, fixationCarry=requested)
            released = unlocked
            assert row["h2Mmol"] >= initial-unlocked and 0 <= reactions <= cfg["chemicalCapacity"], tick
        spent = founder = 0
        prior_bound = bound
        if enabled:
            q = row["prebiotic"]
            assembled, copied, decayed = q["assembled"], q["copied"], q["decayed"]
            assert min(assembled, copied, decayed, q["exact"], q["errors"]) >= 0
            assert copied == q["exact"] + q["errors"], tick
            spent = 400*assembled + 300*copied
            supply = dark if early else 0
            assert assembled + copied <= supply
            if cfg.get("processes") and cfg["copySteps"] > 1:
                assert decayed <= prior_bound + assembled + copied, tick
            else:
                assert decayed + copied <= prior_bound, tick
            remaining = prior_bound + assembled + copied - decayed
            assert 0 <= remaining <= 128, tick
            transfer = 0
            if early and row["lines"][1]["count"]:
                assert tick > 0 and remaining > 0
                first = tick
                transfer = remaining
                founder = min(transfer, 4*row["lines"][1]["count"])
            bound = remaining - transfer
            _check(tick, q, firstPopulation=first, inputMmol=supply, workSpentJ=spent,
                   releasedMmol=supply - assembled - copied + decayed, transferredMmol=transfer,
                   founderCarbonMmol=founder, boundMmol=bound)
            assert len(q["counts"]) == 3 and min(q["counts"]) >= 0 and sum(q["counts"]) == bound, tick
            if first < 0:
                assert not row["planet"]["population"] and not any(row["biomass"]["livingMmol"]), tick
        _redox(row, prev, dark, spent + row.get("processes", {}).get("unavailableJ", 0))
        if "biomass" in row:
            b = row["biomass"]
            opening = prev["biomass"]["detritusMmol"]
            withdrawn = row["oxidizedMmol"] + g["burialFluxMmol"]
            assert withdrawn <= opening, ("Spent protected carbon", tick)
            supply = opening - withdrawn + row["fixedMmol"] + g["returnedCMmol"] + dark
            supply += prior_bound - bound - founder
            _biomass(row, prev, supply, founder, cfg["assimilationPermille"])
            assert b["detritusMmol"] + sum(b["livingMmol"]) + bound == row["cMmol"], ("C labels", tick)
