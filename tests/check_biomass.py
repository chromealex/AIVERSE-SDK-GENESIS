"""Independently replay the six biomass labels from complete earthCarbon observations."""


def _divide(amount, capacities):
    """Integer proportional allocation. Earlier groups win ties."""
    total = sum(capacities)
    assert 0 <= amount <= total
    if not total:
        return [0] * len(capacities)
    shares = [divmod(amount * cap, total) for cap in capacities]
    order = sorted(range(len(shares)), key=lambda i: -shares[i][1])
    extras = set(order[:amount - sum(n for n, _ in shares)])
    return [n + int(i in extras) for i, (n, _) in enumerate(shares)]


def audit_biomass(rows, cfg):
    """Check all per-step fluxes, labels and rounding carries. Requires interval 1."""
    assert rows and rows[0]["tick"] == 0
    if not cfg.get("biomass"):
        assert all("biomass" not in row for row in rows)
        return
    efficiency = cfg["assimilationPermille"]
    assert 0 <= efficiency <= 1000
    living = [0] * 6
    turnover = [0] * 6
    feeding = [0] * 2
    uptake = [0] * 3

    for tick, row in enumerate(rows):
        assert tick == row["tick"], ("Expected consecutive observations", tick)
        web = row.get("foodWeb", {})
        counts = [line["count"] for line in row["lines"]]
        counts += [web.get("herbivores", 0), web.get("predators", 0)]
        assert len(counts) == 6 and min(counts) >= 0
        capacity = [4 * n for n in counts]
        # With withdrawals restricted to old detritus, the unlabeled remainder
        # of final C before this step's turnover is the basal supply.
        supply = row["cMmol"] - sum(living)
        assert supply >= 0, ("Opening biomass was spent externally", tick)
        available = [sum(living[:2]), living[4]]
        removed = []
        for i, field in enumerate(("eatenBasalMilli", "eatenHerbivoreMilli")):
            demand = web.get(field, 0)
            assert demand >= 0
            whole, part = divmod(4 * demand + feeding[i], 1000)
            removed.append(min(available[i], whole))
            feeding[i] = part if whole < available[i] else 0
        grazed, hunted = removed
        bitten = _divide(grazed, living[:2]) + [0, 0, hunted, 0]
        survivors = []
        for i, old in enumerate(living):
            left = old - bitten[i]
            aged, part = divmod(left + turnover[i], 20)
            survivors.append(min(capacity[i], left - aged))
            turnover[i] = part if survivors[i] else 0
        retired = sum(living) - sum(survivors) - sum(removed)
        assert retired >= 0
        gaps = [cap - n for cap, n in zip(capacity, survivors, strict=True)]
        room = [sum(gaps[:4]), gaps[4], gaps[5]]
        gains = []
        for i, offered in enumerate((min(room[0], supply), grazed, hunted)):
            whole, part = divmod(offered * efficiency + uptake[i], 1000)
            gains.append(min(room[i], whole))
            uptake[i] = part if efficiency and whole < room[i] else 0
            assert 0 <= gains[i] <= offered
        added = _divide(gains[0], gaps[:4]) + gains[1:]
        living = [n + delta for n, delta in zip(survivors, added, strict=True)]
        assert all(0 <= n <= cap for n, cap in zip(living, capacity, strict=True))
        target = sum(capacity[:2])
        support = 1000 * sum(living[:2]) // target if target else 0
        expected = dict(livingMmol=living, detritusMmol=supply + retired + sum(removed) - sum(gains),
                        turnoverMmol=retired, grazedMmol=grazed, huntedMmol=hunted,
                        uptakeMmol=gains[0], herbivoreGainMmol=gains[1], predatorGainMmol=gains[2],
                        turnoverCarry=turnover, feedingCarry=feeding, assimilationCarry=uptake,
                        supportPermille=support)
        for key, value in expected.items():
            got = row["biomass"][key]
            assert got == value, ("Biomass mismatch", tick, key, got, value)
