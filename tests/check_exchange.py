"""Audit the two-layer oxygen and membrane budgets in a full earthOrigins history."""


def compare(tick, observed, **expected):
    for name, value in expected.items():
        assert observed[name] == value, (tick, name, observed[name], value)


def membrane_step(row, prior, variation):
    tick = row["tick"]
    m = row["membranes"]
    work = row["anaerobicJ"] + row["aerobicJ"]
    activity = row["geology"]["waterActivityPermille"]
    assert m["workJ"] == work == m["costJ"] + m["usefulJ"]
    assert m["waterActivityPermille"] == activity
    if not prior["planet"]["population"]:
        compare(tick, m, costJ=0, usefulJ=work, usefulPermille=1000 if work else 0,
                stabilityPermille=0, transportPermille=0, sharesPpm=[0]*3,
                fitnessPermille=[0]*3, costPermille=[0]*3)
        return work
    initial = prior["membranes"]["sharesPpm"]
    shares = initial if any(initial) else [0, 1000000, 0]
    hot = min(1000, max(0, row["temperatureMilliK"] - 293150) // 45)
    cold = min(1000, max(0, 293150 - row["temperatureMilliK"]) // 45)
    dry = 1000 - activity
    stable = [810 - 3*hot//5 - dry//5, 990 - hot//3 - cold//4 - dry//6, 980 - cold//2 - hot//12 - dry//20]
    rates = [activity * t // 1000 for t in (990-cold//5, 900-cold//2, 710-3*cold//5)]
    prices = [85+hot//2+dry//3, 120+cold//8+hot//4+dry//5, 180+cold//5+hot//20+dry//15]
    fitness = [500 + a//3 + b//4 - c//2 for a, b, c in zip(stable, rates, prices, strict=True)]

    def weighted(values):
        return sum(p*v for p, v in zip(shares, values, strict=True))

    cost = weighted(prices)*work//1000000000
    useful = work-cost
    compare(tick, m, stabilityPermille=weighted(stable)//1000000,
            transportPermille=weighted(rates)//1000000, costPermille=prices, costJ=cost,
            usefulJ=useful, usefulPermille=1000*useful//work if work else 0, fitnessPermille=fitness)
    if any(initial) and work:
        selected = [p*f for p, f in zip(shares, fitness, strict=True)]
        left, middle, right = [w*variation//100000 for w in selected]
        changes = (middle-left, left+right-2*middle, middle-right)
        quotas = [divmod(1000000*(w+d), sum(selected)) for w, d in zip(selected, changes, strict=True)]
        order = sorted(range(3), key=lambda k: (-quotas[k][1], k))
        extras = order[:1000000-sum(q for q, _ in quotas)]
        shares = [q+int(k in extras) for k, (q, _) in enumerate(quotas)]
    assert m["sharesPpm"] == shares and sum(shares) == 1000000, tick
    return useful


def ocean_step(row, prior, atmospheric, current, carry):
    tick = row["tick"]
    start, end = prior["oceanOxygen"], row["oceanOxygen"]
    used = row["oxidizedMmol"]
    remaining = start["totalMmol"] - used
    assert remaining >= 0
    top = start["surfaceMmol"]
    if start["totalMmol"]:
        top -= used * top // start["totalMmol"]
    bottom = remaining-top
    knots = (1585, 1436, 1305, 1191, 1090, 1000, 920)
    t = min(30000, max(0, row["temperatureMilliK"] - 273150))
    i = min(5, t//5000)
    factor = knots[i] + ((knots[i+1]-knots[i])*(t-5000*i)+2500)//5000
    pa = row["planet"]["pressurePa"] * atmospheric // 1000000
    wet = row["liquidPermille"][0]
    target = min(1000000, (101400*pa*factor*wet + 500000000000)//1000000000000)
    if wet:
        gap = (target+2)//5 - top
        magnitude = (abs(gap)+1)//2
        flux = min(magnitude, atmospheric, 1000000-remaining) if gap >= 0 else -min(magnitude, top, 1000000-atmospheric)
        delta = (4*(remaining+flux)+2)//5 - bottom
        pending = abs(delta)*current + (abs(carry) if carry*delta > 0 else 0)
        sign = 1 if delta >= 0 else -1
        vertical, residual = divmod(pending, 1000)
        vertical *= sign
        carry = residual * sign
    else:
        flux = -min(remaining, 1000000-atmospheric)
        vertical = min(0, top+flux)
        carry = 0
    compare(tick, end, consumedMmol=used, oxygenPa=pa, solubilityPermille=factor, targetMmol=target,
            airToSeaMmol=flux, surfaceToDeepMmol=vertical, surfaceMmol=top+flux-vertical,
            deepMmol=bottom+vertical, totalMmol=remaining+flux)
    assert end["totalMmol"] == end["surfaceMmol"] + end["deepMmol"]
    assert 0 <= atmospheric-flux == row["oxygenPpm"] <= 1000000
    return carry


def audit_exchange(rows, cfg):
    """Requires interval=1. Does not require map samples."""
    assert rows and rows[0]["tick"] == 0
    carry = produced = consumed = 0
    for tick, row in enumerate(rows):
        assert row["tick"] == tick, "Expected a full earthOrigins history"
        for key in ("membranes", "oceanOxygen"):
            assert (key in row) == bool(cfg[key])
            if not tick and cfg[key]:
                for v in row[key].values():
                    assert v == ([0]*3 if isinstance(v, list) else 0)
        if not tick:
            continue
        prior = rows[tick-1]
        work = row["anaerobicJ"] + row["aerobicJ"]
        useful = membrane_step(row, prior, cfg["membraneVariationPermille"]) if cfg["membranes"] else work
        if "respiration" in row:
            chemical = row["anaerobicJ"]*useful//work if work else 0
            aerobic = useful-chemical
            compare(tick, row["respiration"], chemicalPermille=min(1000, 1000*chemical//2620),
                    aerobicPermille=min(1000, 1000*aerobic//19700))
        geology = row["geology"]
        sinks = geology["ironSinkMmol"] + geology["hydrogenSinkMmol"]
        atmospheric = prior["oxygenPpm"] + row["fixedMmol"] - sinks
        source = prior["oceanOxygen"]["totalMmol"] if cfg["oceanOxygen"] else prior["oxygenPpm"]
        if "biomass" in row:
            request = row["biomass"]["oxidationRequestPermille"]
            assert row["oxidizedMmol"] == min(source, prior["biomass"]["detritusMmol"], request//4), tick
        if cfg["oceanOxygen"]:
            carry = ocean_step(row, prior, atmospheric, cfg["currentPermille"], carry)
        else:
            assert row["oxygenPpm"] == atmospheric - row["oxidizedMmol"], tick
        produced += row["fixedMmol"]
        consumed += sinks + row["oxidizedMmol"]
        compare(tick, row["oxygenation"], producedMmol=produced, consumedMmol=consumed)
        dissolved = row.get("oceanOxygen", {}).get("totalMmol", 0)
        assert rows[0]["oxygenPpm"] + produced - consumed == row["oxygenPpm"] + dissolved, tick
