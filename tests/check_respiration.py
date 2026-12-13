"""Independently replay respiration and the lagged oxidation request in earthCarbon."""


def redistribute(shares, fitness, variation):
    """Tridiagonal transition, followed by largest-remainder normalization."""
    selected = [s * w for s, w in zip(shares, fitness, strict=True)]
    left, middle, right = [w * variation // 100000 for w in selected]
    weights = [selected[0] - left + middle,
               selected[1] + left - 2 * middle + right,
               selected[2] + middle - right]
    total = sum(selected)
    assert total == sum(weights) and min(weights) >= 0
    quotas = [divmod(weight * 1000000, total) for weight in weights]
    order = sorted(range(3), key=lambda i: (-quotas[i][1], i))
    extras = order[:1000000 - sum(q for q, _ in quotas)]
    return [q + int(i in extras) for i, (q, _) in enumerate(quotas)]


def audit_respiration(rows, cfg):
    """Check every tick starting at zero. No map samples are required."""
    assert rows and rows[0]["tick"] == 0
    enabled = cfg["respirationEvolution"]
    accounting = cfg["biomass"]
    assert not enabled or accounting
    previous_shares = [0, 0, 0]
    previous_demand = 0
    first = -1
    for tick, row in enumerate(rows):
        assert row["tick"] == tick, "Respiration audit requires interval=1"
        assert ("respiration" in row) == bool(enabled)
        assert ("biomass" in row) == bool(accounting)
        if not accounting:
            continue
        bio = row["biomass"]
        metal = bio["aerobicCofactorPermille"]
        assert 0 <= metal <= 1000
        assert row["aerobicJ"] == 394 * row["oxidizedMmol"]
        assert row["anaerobicJ"] == 131 * row["reducedMmol"]
        if tick == 0:
            assert metal == bio["oxidationRequestPermille"] == row["oxidizedMmol"] == 0
        else:
            prior = rows[tick - 1]
            baseline = min(1000, prior["ecosystems"]["photoActivity"] // 3 + prior["support"])
            request = baseline * metal // 1000 if row["liquidPermille"][0] else 0
            if enabled:
                request = request * previous_demand // 1000
            assert bio["oxidationRequestPermille"] == request, (tick, request, bio["oxidationRequestPermille"])
            available = min(prior["oxygenPpm"], prior["biomass"]["detritusMmol"])
            assert row["oxidizedMmol"] == min(available, 250 * request // 1000), tick
        if not enabled:
            continue

        observed = row["respiration"]
        if tick == 0:
            assert observed["firstAerobicWork"] == -1
            assert observed["sharesPpm"] == observed["fitnessPermille"] == [0, 0, 0]
            for key in ("oxygenPa", "availabilityPermille", "toxicityPermille", "carbonPermille",
                        "chemicalPermille", "aerobicPermille", "supportPermille", "demandPermille"):
                assert observed[key] == 0, key
            continue
        if first < 0 and row["aerobicJ"] > 0:
            first = tick
        pressure = row["planet"]["pressurePa"] * row["oxygenPpm"] // 1000000
        oxygen = 1000 * pressure // (pressure + 1000)
        toxicity = 1000 * pressure // (pressure + 500)
        carbon = 1000 * bio["detritusMmol"] // (bio["detritusMmol"] + 250)
        chemical = min(1000, row["anaerobicJ"] * 1000 // 2620)
        aerobic = min(1000, row["aerobicJ"] * 1000 // 19700)
        supply = min(oxygen, carbon)
        earned = min(supply, aerobic)
        occupied = any(bio["livingMmol"]) and any(line["count"] for line in row["lines"][:2])
        shares = [0, 0, 0]
        fitness = [0, 0, 0]
        support = 0
        if occupied:
            fitness = [1000 + 120 * chemical // 1000 - 350 * toxicity // 1000,
                       940 + 80 * chemical // 1000 + supply // 10 + 160 * earned // 1000 - toxicity // 20,
                       850 + supply // 5 + 350 * earned // 1000]
            if any(previous_shares):
                shares = redistribute(previous_shares, fitness, cfg["respirationVariationPermille"])
                routes = (chemical // 4, max(chemical // 5, 850 * aerobic // 1000), aerobic)
                support = sum(q * v for q, v in zip(previous_shares, routes, strict=True)) // 1000000
            else:
                shares = [1000000, 0, 0]
        demand = (3 * shares[1] + 5 * shares[2]) * supply // 5000000
        expected = dict(firstAerobicWork=first, oxygenPa=pressure, availabilityPermille=oxygen,
                        toxicityPermille=toxicity, carbonPermille=carbon, chemicalPermille=chemical,
                        aerobicPermille=aerobic, demandPermille=demand, supportPermille=support,
                        sharesPpm=shares, fitnessPermille=fitness)
        for key, value in expected.items():
            assert observed[key] == value, (tick, key, observed[key], value)
        previous_shares = shares
        previous_demand = demand
